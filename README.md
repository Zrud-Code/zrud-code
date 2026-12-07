<p align="center">
  <h1 align="center">Zrud Code</h1>
</p>

<p align="center">
  <b>A self-hosting systems programming language — faster than Rust, syntax like JavaScript + Python, strict typing like TypeScript.</b>
</p>

<p align="center">
  <a href="https://github.com/Zrud-Code/zrud-code/actions/workflows/ci.yml">
    <img src="https://img.shields.io/github/actions/workflow/status/Zrud-Code/zrud-code/ci.yml?branch=main&label=CI" alt="Build Status">
  </a>
  <a href="https://github.com/Zrud-Code/zrud-code/releases">
    <img src="https://img.shields.io/github/v/release/Zrud-Code/zrud-code?label=Version" alt="Version">
  </a>
  <a href="LICENSE">
    <img src="https://img.shields.io/github/license/Zrud-Code/zrud-code" alt="License">
  </a>
  <a href="https://github.com/Zrud-Code/zrud-code/issues">
    <img src="https://img.shields.io/github/issues/Zrud-Code/zrud-code" alt="Issues">
  </a>
  <a href="https://github.com/Zrud-Code/zrud-code/pulls">
    <img src="https://img.shields.io/github/issues-pr/Zrud-Code/zrud-code" alt="Pull Requests">
  </a>
</p>

---

## 🎯 Filosofi

Zrud Code dirancang untuk menjadi bahasa pemrograman sistem yang **mandiri sepenuhnya (self-hosting)**, tanpa ketergantungan pada C, C++, Assembly, atau toolchain pihak ketiga setelah fase bootstrapping selesai.

| Aspek | Zrud Code | Rust | C | Zig |
|-------|-----------|------|---|-----|
| **Sintaks** | JavaScript + Python | Rust-like | C-like | C-like |
| **Typing** | Strict static (TypeScript-style) | Strict static | Weak static | Strict static |
| **Compilasi** | Native binary (ELF/PE/Mach-O) | Native binary (LLVM) | Native binary | Native binary |
| **GC** | Tidak ada | Tidak ada | Tidak ada | Tidak ada |
| **Self-hosting** | ✅ Fase 2 | ❌ (menggunakan Rust) | N/A | ❌ (menggunakan C++) |
| **Syscall native** | `@syscall()` | `libc` / `std::os` | `libc` | `std.os` |
| **Emit byte mentah** | `@emit_bytes()` | ❌ | ❌ | ❌ |

---

## 🚀 Contoh Kode

### Hello World
```zrud
fn main() -> void {
    const nama: string = "Zrud Code";
    print("Halo, " + nama + "!");
    print("Compiler native x86_64 ELF, zero dependencies.");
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
    const n: i32 = 10;
    print("Fibonacci ke-" + n + " = " + fib(n));
}
```

### Match Expression (Rust-style)
```zrud
fn status(code: i32) -> string {
    match code {
        200 => "OK",
        404 => "Not Found",
        500 => "Server Error",
        _   => "Unknown"
    };
}
```

### Async / Await (TypeScript-style)
```zrud
async fn fetch_data(url: string) -> string {
    const response: string = await http.get(url);
    return response;
}

fn main() -> void {
    const data: string = await fetch_data("https://api.example.com");
    print(data);
}
```

### Interface + Impl (Rust-style)
```zrud
interface Drawable {
    fn draw() -> void;
}

impl Drawable for Circle {
    fn draw() -> void {
        print("Drawing circle");
    }
}
```

### Low-Level System (Tanpa C/ASM)
```zrud
fn write_stdout(data: *u8, len: u64) -> void {
    @syscall(SYS_WRITE, 1, data, len);
}

fn main() -> void {
    const msg: *u8 = "Hello from Zrud\n";
    @emit_bytes(msg, 16);
    write_stdout(msg, 16);
}
```

---

## 📦 Instalasi Cepat

### One-liner Install (Linux/macOS)
```bash
curl -fsSL https://raw.githubusercontent.com/Zrud-Code/zrud-code/main/install.sh | bash
```

### Build dari Sumber
```bash
git clone https://github.com/Zrud-Code/zrud-code.git
cd zrud-code
mkdir build && cd build
cmake .. -G "Ninja Multi-Config" -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release --parallel
```

### Menggunakan Zrud CLI
```bash
zrud init my-app
cd my-app
zrud run main.zrud
zrud build --release
zrud test
zrud fmt
zrud doc
```

---

## 📁 Struktur Repositori

```
zrud-code/
├── compiler/          # zrudc-stage0 (C++ seed compiler)
├── std/               # Standard Library (std::io, std::fs, std::net, ...)
├── tools/             # zrud-lsp, zrud-fmt, vscode-zrud
├── tests/             # Unit, integration, dan benchmark
├── docs/              # The Zrud Programming Language book
├── rfcs/              # Request for Comments (fitur baru)
├── examples/          # Contoh program .zrud
├── .github/workflows/ # CI/CD (3 OS: Linux, Windows, macOS)
├── CMakeLists.txt     # Build system
├── Zrud.toml          # Project manifest
└── README.md          # Dokumentasi ini
```

---

## 🗺️ Roadmap

| Fase | Target | Status |
|------|--------|--------|
| **Fase 1** | Seed Compiler (`zrudc-stage0`) — C++/ASM, subset inti `.zrud` → ELF binary | ✅ Selesai |
| **Fase 2** | Pure Zrud Compiler (`zrudc-selfhost`) — 100% `.zrud`/`.zd`, self-compiling | 🚧 Dalam pengembangan |
| **Fase 3** | Zrud CLI (`zrud pkg`, `zrud run`, `zrud build`, `zrud test`, `zrud fmt`, `zrud doc`) | 📋 Terjadwal |
| **Fase 4** | Standard Library `std` mandiri (tanpa libc) | 📋 Terjadwal |
| **Fase 5** | `zrud-lsp` untuk VS Code/Neovim (autocomplete, type hints, diagnostics) | 📋 Terjadwal |
| **Fase 6** | WebAssembly target (`wasm32`) | 📋 Terjadwal |

---

## 🤝 Kontribusi

Kami menyambut kontribusi dari komunitas global. Silakan baca [CONTRIBUTING.md](CONTRIBUTING.md) dan [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) sebelum memulai.

### Good First Issues
- Tambahkan contoh program baru di `examples/`
- Perbaiki dokumentasi di `docs/`
- Tambahkan test case di `tests/unit/`

---

## 📄 Lisensi

Distribusi di bawah [MIT License](LICENSE).

---

<p align="center">
  <b>Zrud Code — Sistem programming yang cepat, ringan, dan mandiri.</b><br>
  <i>Dibangun oleh komunitas, untuk komunitas.</i>
</p>
