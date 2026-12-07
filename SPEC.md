# Spesifikasi Bahasa Zrud Code

Versi: 1.0.0  
Tanggal: 2026-12-07  
Status: Draft (Fase 1 - Seed Compiler)

---

## 1. Identitas

| Properti | Nilai |
|----------|-------|
| Nama Bahasa | Zrud Code |
| Ekstensi Utama | `.zrud` |
| Ekstensi Alias | `.zd` |
| Target | Native binary (x86_64, ARM64, WASM) |
| Format Objek | ELF (Linux), PE (Windows), Mach-O (macOS) |
| Ketergantungan | 0 (zero-dependency setelah bootstrapping) |
| Garbage Collector | Tidak ada |
| Manajemen Memori | Deterministik (seperti Zig) |

---

## 2. Sintaks (Hybrid JavaScript + Rust + Python)

### 2.1 Kata Kunci Wajib

`let`, `const`, `fn`, `return`, `if`, `else`, `while`, `for`, `match`, `impl`, `interface`, `async`, `await`, `true`, `false`, `void`, `mut`, `pub`, `priv`, `use`, `mod`, `struct`, `enum`, `trait`, `where`, `move`, `unsafe`, `static`, `sizeof`, `typeof`, `syscall`, `emit_bytes`, `break`, `continue`, `in`, `as`

### 2.2 Deklarasi Variabel

```zrud
let x: i32 = 10;        // mutable
const y: i32 = 20;      // immutable
let mut z: f64 = 3.14;  // mutable explicit
```

### 2.3 Fungsi

```zrud
fn nama(param: i32, param2: string) -> i32 {
    return param + 1;
}

async fn fetch(url: string) -> string {
    const data: string = await http.get(url);
    return data;
}
```

### 2.4 Match Expression

```zrud
match nilai {
    1 => "satu",
    2 => "dua",
    _   => "lainnya"
};
```

### 2.5 Interface + Impl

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

### 2.6 Low-Level System (Tanpa C/ASM)

```zrud
fn write_stdout(data: *u8, len: u64) -> void {
    @syscall(SYS_WRITE, 1, data, len);
}

fn main() -> void {
    const msg: *u8 = "Hello from Zrud\n";
    @emit_bytes(msg, 16);
}
```

---

## 3. Sistem Tipe (Strict Static Typing)

### 3.1 Tipe Primitif

| Tipe | Ukuran | Deskripsi |
|------|--------|-----------|
| `i8` | 8 bit | Signed integer |
| `i16` | 16 bit | Signed integer |
| `i32` | 32 bit | Signed integer |
| `i64` | 64 bit | Signed integer |
| `u8` | 8 bit | Unsigned integer |
| `u16` | 16 bit | Unsigned integer |
| `u32` | 32 bit | Unsigned integer |
| `u64` | 64 bit | Unsigned integer |
| `f32` | 32 bit | Floating point |
| `f64` | 64 bit | Floating point |
| `bool` | 1 bit | Boolean |
| `char` | 8 bit | Karakter |
| `str` | variabel | String (UTF-8) |
| `*u8` | pointer | Pointer mentah ke u8 |
| `*void` | pointer | Pointer mentah |

### 3.2 Tipe Komposit

- `Array<T, N>` — Array dengan ukuran tetap
- `Tuple<T1, T2, ...>` — Tuple
- `Optional<T>` atau `T?` — Nilable type
- `Result<T, E>` — Error handling
- `Generics<T>` — Generic type

### 3.3 Aturan Typing

- Tidak ada implicit type coercion
- Local type inference pada `let` dan `const`
- Wajib anotasi tipe eksplisit pada parameter `fn`, return type, dan properti `interface`

---

## 4. Format Biner (ELF64)

Zrud Code menghasilkan file executable ELF64 secara langsung tanpa linker eksternal.

```
ELF Header (64 bytes)
  ├── e_ident: Magic, class=64bit, data=LSB, version, OS ABI
  ├── e_type: ET_EXEC
  ├── e_machine: EM_X86_64
  ├── e_entry: Entry point address
  ├── e_phoff: Program header offset
  └── e_shoff: Section header offset (0 jika tidak ada)

Program Header (PT_LOAD)
  ├── p_type: PT_LOAD
  ├── p_flags: PF_R | PF_X (read + execute)
  ├── p_offset: File offset
  ├── p_vaddr: Virtual address
  ├── p_filesz / p_memsz
  └── p_align: 0x1000
```

---

## 5. Target Arsitektur

| Target | Triple | Status |
|--------|--------|--------|
| x86_64 Linux | `x86_64-linux` | ✅ Fase 1 |
| x86_64 Windows | `x86_64-windows` | 📋 Fase 3 |
| aarch64 macOS | `aarch64-macos` | 📋 Fase 3 |
| wasm32 | `wasm32-unknown-unknown` | 📋 Fase 6 |

---

## 6. Standard Library (std)

| Modul | Deskripsi | Status |
|-------|-----------|--------|
| `std::io` | Input/Output | 📋 Fase 4 |
| `std::fs` | File System | 📋 Fase 4 |
| `std::net` | Async HTTP/TCP | 📋 Fase 4 |
| `std::mem` | Custom Allocator | 📋 Fase 4 |
| `std::sync` | Synchronization | 📋 Fase 4 |
| `std::wasm` | WASM Interop | 📋 Fase 6 |

---

## 7. Tooling (Zrud CLI)

| Perintah | Deskripsi | Status |
|----------|-----------|--------|
| `zrud init` | Inisialisasi proyek baru | 📋 Fase 3 |
| `zrud run` | Jalankan program `.zrud` | 📋 Fase 3 |
| `zrud build` | Build ke native binary | 📋 Fase 3 |
| `zrud test` | Jalankan test suite | 📋 Fase 3 |
| `zrud fmt` | Auto-formatter | 📋 Fase 3 |
| `zrud doc` | Generator dokumentasi | 📋 Fase 3 |

---

## 8. Self-Hosting Roadmap

| Fase | Deskripsi | Status |
|------|-----------|--------|
| **Fase 1** | `zrudc-stage0` — C++ seed compiler, subset inti `.zrud` → ELF | ✅ Selesai |
| **Fase 2** | `zrudc-selfhost` — 100% `.zrud`/`.zd`, self-compiling | 🚧 Dalam pengembangan |
| **Fase 3** | Hapus semua kode C/C++/ASM, compiler mandiri penuh | 📋 Terjadwal |

---

© 2026 Zrud Code Organization
