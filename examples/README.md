# Example Module

`examples/` holds the smallest end-to-end executable surface in the repo.

Current contents:

- [`demo_main.cpp`](demo_main.cpp): the `wildfire_demo` smoke path

Use this module when you want:

- a minimal example of engine setup and advancement
- a fast sanity check outside the larger bridge or Unreal workflows

The managed way to run it is:

```powershell
powershell -ExecutionPolicy Bypass -File scripts\smoke_demo.ps1 -Configuration Debug
```

For maintenance guidance, see [`README.dev.md`](README.dev.md).
