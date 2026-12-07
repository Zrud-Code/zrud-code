# Zrud Code

A self-hosting systems programming language — faster than Rust, syntax like JavaScript + Python, strict typing like TypeScript.

[![CI](https://img.shields.io/github/actions/workflow/status/Zrud-Code/zrud-code/ci.yml?branch=main&label=CI)](https://github.com/Zrud-Code/zrud-code/actions/workflows/ci.yml)
[![Version](https://img.shields.io/github/v/release/Zrud-Code/zrud-code?label=Version)](https://github.com/Zrud-Code/zrud-code/releases)
[![License](https://img.shields.io/github/license/Zrud-Code/zrud-code)](LICENSE)
[![Issues](https://img.shields.io/github/issues/Zrud-Code/zrud-code)](https://github.com/Zrud-Code/zrud-code/issues)
[![Pull Requests](https://img.shields.io/github/issues-pr/Zrud-Code/zrud-code)](https://github.com/Zrud-Code/zrud-code/pulls)

---

## Philosophy

Zrud Code is designed to be a **fully self-hosting systems programming language** with zero dependency on C, C++, Assembly, or third-party toolchains after the bootstrapping phase is complete.

| Aspect | Zrud Code | Rust | C | Zig |
|--------|-----------|------|---|-----|
| **Syntax** | JavaScript + Python | Rust-like | C-like | C-like |
| **Typing** | Strict static (TypeScript-style) | Strict static | Weak static | Strict static |
| **Compilation** | Native binary (ELF/PE/Mach-O) | Native binary (LLVM) | Native binary | Native binary |
| **Garbage Collector** | None | None | None | None |
| **Self-hosting** | Phase 2 | No (uses Rust) | N/A | No (uses C++) |
| **Native syscall** | `@syscall()` | `libc` / `std::os` | `libc` | `std.os` |
| **Raw byte emit** | `@emit_bytes()` | No | No | No |

---

## Code Examples

### Hello World

```zrud
fn main() -> void {
    const name: string = "Zrud Code";
    print("Hello, " + name + "!");
    print("Native x86_64 ELF binary, zero dependencies.");
}
```

### Fibonacci

```zrud
fn fib(n: i32) -> i32 {
    if n <= 1 {
        return n;
    }
    return fib(n - 1) + fib(n - 2);
}

fn main() -> void {
    print(fib(40));
}
```

### Match Expression

```zrud
fn classify(x: i32) -> string {
    match x {
        0 => "zero",
        1 => "one",
        _ => "other",
    }
}
```

### Async HTTP Server

```zrud
async fn main() -> void {
    const server = net::HttpServer::new(8080);
    server.get("/hello", async |req| {
        return { status: 200, body: "Hello from Zrud Code" };
    });
    await server.listen();
}
```

---

## Installation

### One-liner Install Script

```bash
curl -fsSL https://raw.githubusercontent.com/Zrud-Code/zrud-code/main/install.sh | sh
```

### Build from Source

```bash
git clone https://github.com/Zrud-Code/zrud-code.git
cd zrud-code
mkdir build && cd build
cmake .. -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release
make -j$(nproc)
./zrudc examples/hello.zrud /tmp/hello
chmod +x /tmp/hello
/tmp/hello
```

---

## Roadmap

| Phase | Description | Status |
|-------|-------------|--------|
| **Phase 1** | `zrudc-stage0` — C++ seed compiler, core `.zrud` subset → ELF | ✅ Done |
| **Phase 2** | `zrudc-selfhost` — 100% `.zrud`/`.zd`, self-compiling | 🚧 In Development |
| **Phase 3** | Remove all C/C++/ASM code, fully independent compiler | 📋 Scheduled |
| **Phase 4** | Standard library: `std::io`, `std::fs`, `std::net`, `std::mem`, `std::sync` | 📋 Scheduled |
| **Phase 5** | `zrud` CLI: `init`, `run`, `build`, `test`, `fmt`, `doc` | 📋 Scheduled |
| **Phase 6** | WebAssembly target (`wasm32`) | 📋 Scheduled |

---

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for guidelines on how to contribute to Zrud Code.

## License

MIT License. See [LICENSE](LICENSE) for details.

## Security

See [SECURITY.md](SECURITY.md) for our security policy.
