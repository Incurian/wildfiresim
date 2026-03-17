#include "wf/net.hpp"

#include <array>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>

#ifdef _WIN32
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#endif

namespace wf {

namespace {

#ifdef _WIN32
using NativeSocket = SOCKET;
constexpr NativeSocket kInvalidSocket = INVALID_SOCKET;
#else
using NativeSocket = int;
constexpr NativeSocket kInvalidSocket = -1;
#endif

NativeSocket toNative(std::intptr_t handle) {
    return static_cast<NativeSocket>(handle);
}

std::intptr_t fromNative(NativeSocket handle) {
    return static_cast<std::intptr_t>(handle);
}

#ifdef _WIN32
int lastSocketError() {
    return static_cast<int>(WSAGetLastError());
}
#else
int lastSocketError() {
    return errno;
}
#endif

std::string socketErrorMessage(const char* context) {
    return std::string(context) + " (error=" + std::to_string(lastSocketError()) + ")";
}

void closeNative(NativeSocket socket_handle) {
    if (socket_handle == kInvalidSocket) {
        return;
    }
#ifdef _WIN32
    closesocket(socket_handle);
#else
    close(socket_handle);
#endif
}

void ensureSocketSystem() {
#ifdef _WIN32
    // Winsock needs one process-wide startup; POSIX sockets do not.
    static const bool initialized = []() {
        WSADATA wsa_data{};
        const int rc = WSAStartup(MAKEWORD(2, 2), &wsa_data);
        if (rc != 0) {
            throw std::runtime_error("WSAStartup failed (error=" + std::to_string(rc) + ")");
        }
        return true;
    }();
    (void)initialized;
#endif
}

addrinfo* resolveAddress(const std::string& host, std::uint16_t port, int socktype, int flags) {
    ensureSocketSystem();

    addrinfo hints{};
    hints.ai_family = AF_INET;
    hints.ai_socktype = socktype;
    hints.ai_protocol = (socktype == SOCK_STREAM) ? IPPROTO_TCP : 0;
    hints.ai_flags = flags;

    addrinfo* result = nullptr;
    const std::string port_text = std::to_string(port);
    const int rc = getaddrinfo(host.empty() ? nullptr : host.c_str(), port_text.c_str(), &hints, &result);
    if (rc != 0 || result == nullptr) {
#ifdef _WIN32
        throw std::runtime_error(std::string("getaddrinfo failed: ") + gai_strerrorA(rc));
#else
        throw std::runtime_error(std::string("getaddrinfo failed: ") + gai_strerror(rc));
#endif
    }
    return result;
}

} // namespace

Socket::~Socket() {
    close();
}

Socket::Socket(Socket&& other) noexcept
    : native_handle_(other.native_handle_) {
    other.native_handle_ = -1;
}

Socket& Socket::operator=(Socket&& other) noexcept {
    if (this != &other) {
        close();
        native_handle_ = other.native_handle_;
        other.native_handle_ = -1;
    }
    return *this;
}

bool Socket::valid() const {
    return toNative(native_handle_) != kInvalidSocket;
}

void Socket::close() {
    const NativeSocket socket_handle = toNative(native_handle_);
    if (socket_handle == kInvalidSocket) {
        return;
    }
    closeNative(socket_handle);
    native_handle_ = -1;
}

Socket listenTcp(const std::string& host, std::uint16_t port, int backlog) {
    std::unique_ptr<addrinfo, decltype(&freeaddrinfo)> addresses(resolveAddress(host, port, SOCK_STREAM, AI_PASSIVE), &freeaddrinfo);

    for (addrinfo* it = addresses.get(); it != nullptr; it = it->ai_next) {
        NativeSocket socket_handle = socket(it->ai_family, it->ai_socktype, it->ai_protocol);
        if (socket_handle == kInvalidSocket) {
            continue;
        }

        const int reuse = 1;
        setsockopt(socket_handle, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<const char*>(&reuse), sizeof(reuse));

        if (bind(socket_handle, it->ai_addr, static_cast<int>(it->ai_addrlen)) == 0 &&
            listen(socket_handle, backlog) == 0) {
            return Socket(fromNative(socket_handle));
        }

        closeNative(socket_handle);
    }

    throw std::runtime_error(socketErrorMessage("failed to bind TCP listener"));
}

Socket connectTcp(const std::string& host, std::uint16_t port) {
    std::unique_ptr<addrinfo, decltype(&freeaddrinfo)> addresses(resolveAddress(host, port, SOCK_STREAM, 0), &freeaddrinfo);

    for (addrinfo* it = addresses.get(); it != nullptr; it = it->ai_next) {
        NativeSocket socket_handle = socket(it->ai_family, it->ai_socktype, it->ai_protocol);
        if (socket_handle == kInvalidSocket) {
            continue;
        }
        if (connect(socket_handle, it->ai_addr, static_cast<int>(it->ai_addrlen)) == 0) {
            return Socket(fromNative(socket_handle));
        }
        closeNative(socket_handle);
    }

    throw std::runtime_error(socketErrorMessage("failed to connect TCP socket"));
}

Socket acceptTcp(const Socket& listener, int timeout_ms, SocketAddress* out_peer) {
    const auto wait = waitSocket(listener, true, false, timeout_ms);
    if (!wait.readable) {
        return {};
    }

    sockaddr_storage storage{};
#ifdef _WIN32
    int storage_size = sizeof(storage);
#else
    socklen_t storage_size = sizeof(storage);
#endif
    NativeSocket accepted = accept(toNative(listener.nativeHandle()), reinterpret_cast<sockaddr*>(&storage), &storage_size);
    if (accepted == kInvalidSocket) {
        throw std::runtime_error(socketErrorMessage("accept failed"));
    }

    if (out_peer != nullptr) {
        char host_text[NI_MAXHOST] = {};
        char service_text[NI_MAXSERV] = {};
        if (getnameinfo(
                reinterpret_cast<const sockaddr*>(&storage),
                storage_size,
                host_text,
                static_cast<int>(std::size(host_text)),
                service_text,
                static_cast<int>(std::size(service_text)),
                NI_NUMERICHOST | NI_NUMERICSERV) == 0) {
            out_peer->host = host_text;
            out_peer->port = static_cast<std::uint16_t>(std::stoi(service_text));
        }
    }

    return Socket(fromNative(accepted));
}

SocketWaitResult waitSocket(const Socket& socket, bool want_read, bool want_write, int timeout_ms) {
    SocketWaitResult result;
    if (!socket.valid()) {
        return result;
    }

    fd_set read_set;
    fd_set write_set;
    FD_ZERO(&read_set);
    FD_ZERO(&write_set);

    NativeSocket native_socket = toNative(socket.nativeHandle());
    if (want_read) {
        FD_SET(native_socket, &read_set);
    }
    if (want_write) {
        FD_SET(native_socket, &write_set);
    }

    timeval timeout{};
    timeout.tv_sec = timeout_ms / 1000;
    timeout.tv_usec = (timeout_ms % 1000) * 1000;

    const int rc = select(
#ifdef _WIN32
        0,
#else
        native_socket + 1,
#endif
        want_read ? &read_set : nullptr,
        want_write ? &write_set : nullptr,
        nullptr,
        &timeout);
    if (rc < 0) {
        throw std::runtime_error(socketErrorMessage("select failed"));
    }

    result.readable = want_read && FD_ISSET(native_socket, &read_set);
    result.writable = want_write && FD_ISSET(native_socket, &write_set);
    return result;
}

std::size_t sendSome(const Socket& socket, const char* data, std::size_t size) {
    const int sent = send(toNative(socket.nativeHandle()), data, static_cast<int>(size), 0);
    if (sent < 0) {
        throw std::runtime_error(socketErrorMessage("send failed"));
    }
    return static_cast<std::size_t>(sent);
}

std::size_t recvSome(const Socket& socket, char* data, std::size_t size) {
    const int received = recv(toNative(socket.nativeHandle()), data, static_cast<int>(size), 0);
    if (received < 0) {
        throw std::runtime_error(socketErrorMessage("recv failed"));
    }
    return static_cast<std::size_t>(received);
}

std::uint16_t localPort(const Socket& socket) {
    sockaddr_in address{};
#ifdef _WIN32
    int address_size = sizeof(address);
#else
    socklen_t address_size = sizeof(address);
#endif
    if (getsockname(toNative(socket.nativeHandle()), reinterpret_cast<sockaddr*>(&address), &address_size) != 0) {
        throw std::runtime_error(socketErrorMessage("getsockname failed"));
    }
    return ntohs(address.sin_port);
}

} // namespace wf
