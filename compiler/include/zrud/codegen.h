#pragma once

#include "zrud/parser.h"
#include <cstdint>
#include <vector>
#include <string>
#include <unordered_map>
#include <fstream>

namespace zrud {

// ---------- x86_64 Machine Code Emitter ----------
class X86_64Emitter {
public:
    void emit_byte(uint8_t b);
    void emit_bytes(const std::vector<uint8_t>& bytes);
    void emit_u32(uint32_t value);
    void emit_u64(uint64_t value);
    void emit_i32(int32_t value);
    void align_to(size_t boundary);

    const std::vector<uint8_t>& buffer() const { return buffer_; }
    size_t offset() const { return buffer_.size(); }

private:
    std::vector<uint8_t> buffer_;
};

// ---------- ELF64 Writer ----------
struct Elf64Header {
    uint8_t  e_ident[16];
    uint16_t e_type;
    uint16_t e_machine;
    uint32_t e_version;
    uint64_t e_entry;
    uint64_t e_phoff;
    uint64_t e_shoff;
    uint32_t e_flags;
    uint16_t e_ehsize;
    uint16_t e_phentsize;
    uint16_t e_phnum;
    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
} __attribute__((packed));

struct Elf64Phdr {
    uint32_t p_type;
    uint32_t p_flags;
    uint64_t p_offset;
    uint64_t p_vaddr;
    uint64_t p_paddr;
    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t p_align;
} __attribute__((packed));

class ElfWriter {
public:
    ElfWriter(uint64_t entry_point);
    void add_load_segment(uint64_t vaddr, uint64_t filesz, uint64_t memsz, uint64_t offset, uint32_t flags);
    void write(const std::string& filename, const std::vector<uint8_t>& code);

private:
    uint64_t entry_point_;
};

// ---------- Code Generator ----------
class CodeGen {
public:
    CodeGen();
    void generate(const std::vector<StmtPtr>& statements, const std::string& output_file);
    void emit_binary(const std::string& filename);

private:
    X86_64Emitter emitter_;
    ElfWriter elf_writer_;
    std::unordered_map<std::string, size_t> function_offsets_;
    size_t next_reg_ = 0;

    size_t alloc_reg();
    void free_reg(size_t reg);
    void compile_expr(const Expr* expr);
    void compile_stmt(const Stmt* stmt);
    void compile_block(const BlockStmt* block);
    void compile_function(const FunctionStmt* fn);
    void emit_prologue();
    void emit_epilogue();
    void emit_syscall_write(int fd, const char* str, size_t len);
    void emit_exit(int code);
};

} // namespace zrud
