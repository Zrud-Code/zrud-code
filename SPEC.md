# Zrud Code Language Specification

Version: 1.0.0  
Date: 2026-12-07  
Status: Draft (Phase 1 - Seed Compiler)

---

## 1. Identity

| Property | Value |
|----------|-------|
| Language Name | Zrud Code |
| Main Extension | `.zrud` |
| Alias Extension | `.zd` |
| Target | Native binary (x86_64, ARM64, WASM) |
| Object Format | ELF (Linux), PE (Windows), Mach-O (macOS) |
| Dependencies | 0 (zero-dependency after bootstrapping) |
| Garbage Collector | None |
| Memory Management | Deterministic (like Zig) |

---

## 2. Syntax (Hybrid JavaScript + Rust + Python)

### 2.1 Required Keywords

`let`, `const`, `fn`, `return`, `if`, `else`, `while`, `for`, `match`, `impl`, `interface`, `async`, `await`, `true`, `false`, `void`, `mut`, `pub`, `priv`, `use`, `mod`, `struct`, `enum`, `trait`, `where`, `move`, `unsafe`, `static`, `sizeof`, `typeof`, `syscall`, `emit_bytes`, `break`, `continue`, `in`, `as`

### 2.2 Variable Declaration

```zrud
let x: i32 = 42;
const name: string = "Zrud";
let mut counter: i32 = 0;
```

### 2.3 Function Declaration

```zrud
fn add(a: i32, b: i32) -> i32 {
    return a + b;
}

async fn fetch_data(url: string) -> string {
    // async/await support
}
```

### 2.4 Match Expression

```zrud
fn classify(x: i32) -> string {
    match x {
        0 => "zero",
        1 => "one",
        _ => "other",
    }
}
```

### 2.5 Impl and Interface

```zrud
interface Drawable {
    fn draw() -> void;
}

struct Circle {
    radius: f64;
}

impl Drawable for Circle {
    fn draw() -> void {
        // implementation
    }
}
```

### 2.6 Low-Level System (No C/ASM)

```zrud
@syscall(SYS_WRITE, 1, buffer, length);
@emit_bytes(0x48, 0x89, 0xe5);
```

---

## 3. Type System (Strict Static Typing)

### 3.1 Built-in Types

| Type | Description |
|------|-------------|
| `i8`, `i16`, `i32`, `i64` | Signed integers |
| `u8`, `u16`, `u32`, `u64` | Unsigned integers |
| `f32`, `f64` | Floating point |
| `bool` | Boolean |
| `char` | Character |
| `string` | UTF-8 string |
| `*T` | Raw pointer to T |
| `*void` | Raw untyped pointer |

### 3.2 Composite Types

- `Array<T, N>` — Fixed-size array
- `Tuple<T1, T2, ...>` — Tuple
- `Optional<T>` or `T?` — Nilable type
- `Result<T, E>` — Error handling

### 3.3 Rules

- No implicit type coercion
- Local type inference on `let` and `const`
- Explicit type annotation required on `fn` parameters, return types, and `interface` properties

---

## 4. Binary Format

Zrud Code generates ELF64 executable files directly without an external linker.

### 4.1 ELF Header Structure

```
ELF Header (64 bytes)
  ├── e_ident: magic, class=64bit, data=LSB, version, OS ABI
  ├── e_type: ET_EXEC
  ├── e_machine: EM_X86_64
  ├── e_entry: entry point address
  ├── e_phoff: program header offset
  └── e_shoff: section header offset

Program Header (PT_LOAD)
  ├── p_type: PT_LOAD
  ├── p_offset: file offset
  ├── p_vaddr: virtual address
  ├── p_filesz / p_memsz
  ├── p_flags: R | X (read + execute)
  └── p_align: 0x1000
```

### 4.2 x86_64 Machine Code Encoding

| Zrud Operation | x86_64 Bytes (example) | Description |
|---------------|----------------------|-------------|
| `mov rax, imm64` | `48 B8 <8-byte imm>` | Load immediate |
| `add rax, rbx` | `48 01 C3` | Register-to-register |
| `syscall` | `0F 05` | System call (Linux) |
| `ret` | `C3` | Return from function |

---

## 5. Standard Library (std)

| Module | Description | Phase |
|--------|-------------|-------|
| `std::io` | Input/Output | 4 |
| `std::fs` | File System | 4 |
| `std::net` | Async HTTP/TCP | 4 |
| `std::mem` | Custom Allocator | 4 |
| `std::sync` | Synchronization | 4 |
| `std::wasm` | WASM Interop | 6 |

---

## 6. CLI Tool (`zrud`)

| Command | Description | Phase |
|---------|-------------|-------|
| `zrud init` | Initialize new project | 3 |
| `zrud run` | Run `.zrud` program | 3 |
| `zrud build` | Build to native binary | 3 |
| `zrud test` | Run test suite | 3 |
| `zrud fmt` | Auto-formatter | 3 |
| `zrud doc` | Documentation generator | 3 |

---

## 7. Development Roadmap

| Phase | Description | Status |
|-------|-------------|--------|
| **Phase 1** | `zrudc-stage0` — C++ seed compiler, core `.zrud` subset → ELF | ✅ Done |
| **Phase 2** | `zrudc-selfhost` — 100% `.zrud`/`.zd`, self-compiling | 🚧 In Development |
| **Phase 3** | Remove all C/C++/ASM code, fully independent compiler | 📋 Scheduled |
| **Phase 4** | Standard library modules | 📋 Scheduled |
| **Phase 5** | `zrud` CLI tool | 📋 Scheduled |
| **Phase 6** | WebAssembly target (`wasm32`) | 📋 Scheduled |

---

## 8. Example: Complete Program

```zrud
fn fib(n: i32) -> i32 {
    if n <= 1 {
        return n;
    }
    return fib(n - 1) + fib(n - 2);
}

fn main() -> void {
    const result: i32 = fib(40);
    print(result);
}
```
