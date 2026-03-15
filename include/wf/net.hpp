#pragma once

#include <cstdint>
#include <string>

namespace wf {

class Socket {
public:
    Socket() = default;
    explicit Socket(std::intptr_t native_handle) : native_handle_(native_handle) {}
    ~Socket();

    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    Socket(Socket&& other) noexcept;
    Socket& operator=(Socket&& other) noexcept;

    [[nodiscard]] bool valid() const;
    [[nodiscard]] std::intptr_t nativeHandle() const { return native_handle_; }
    void close();

private:
    std::intptr_t native_handle_ = -1;
};

struct SocketAddress {
    std::string host;
    std::uint16_t port = 0;
};

struct SocketWaitResult {
    bool readable = false;
    bool writable = false;
};

[[nodiscard]] Socket listenTcp(const std::string& host, std::uint16_t port, int backlog = 8);
[[nodiscard]] Socket connectTcp(const std::string& host, std::uint16_t port);
[[nodiscard]] Socket acceptTcp(const Socket& listener, int timeout_ms, SocketAddress* out_peer = nullptr);
[[nodiscard]] SocketWaitResult waitSocket(const Socket& socket, bool want_read, bool want_write, int timeout_ms);
[[nodiscard]] std::size_t sendSome(const Socket& socket, const char* data, std::size_t size);
[[nodiscard]] std::size_t recvSome(const Socket& socket, char* data, std::size_t size);
[[nodiscard]] std::uint16_t localPort(const Socket& socket);

} // namespace wf
