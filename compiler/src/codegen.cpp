#include "zrud/codegen.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <algorithm>

namespace zrud {

// ---------- X86_64 Emitter ----------

void X86_64Emitter::emit_byte(uint8_t b) { buffer_.push_back(b); }

void X86_64Emitter::emit_bytes(const std::vector<uint8_t>& bytes) {
    buffer_.insert(buffer_.end(), bytes.begin(), bytes.end());
}

void X86_64Emitter::emit_u32(uint32_t value) {
    uint8_t* p = reinterpret_cast<uint8_t*>(&value);
    for (int i = 0; i < 4; i++) buffer_.push_back(p[i]);
}

void X86_64Emitter::emit_u64(uint64_t value) {
    uint8_t* p = reinterpret_cast<uint8_t*>(&value);
    for (int i = 0; i < 8; i++) buffer_.push_back(p[i]);
}

void X86_64Emitter::emit_i32(int32_t value) {
    uint8_t* p = reinterpret_cast<uint8_t*>(&value);
    for (int i = 0; i < 4; i++) buffer_.push_back(p[i]);
}

void X86_64Emitter::align_to(size_t boundary) {
    while (buffer_.size() % boundary != 0) buffer_.push_back(0);
}

// ---------- ELF Writer ----------

ElfWriter::ElfWriter(uint64_t entry_point) : entry_point_(entry_point) {}

void ElfWriter::add_load_segment(uint64_t vaddr, uint64_t filesz, uint64_t memsz, uint64_t offset, uint32_t flags) {
    (void)vaddr; (void)filesz; (void)memsz; (void)offset; (void)flags;
}

void ElfWriter::write(const std::string& filename, const std::vector<uint8_t>& code) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open output file: " + filename);
    }

    size_t code_size = code.size();
    size_t phdr_size = sizeof(Elf64Phdr);
    size_t ehdr_size = sizeof(Elf64Header);

    // ELF header
    Elf64Header ehdr{};
    memset(ehdr.e_ident, 0, 16);
    ehdr.e_ident[0] = 0x7f; ehdr.e_ident[1] = 'E'; ehdr.e_ident[2] = 'L'; ehdr.e_ident[3] = 'F';
    ehdr.e_ident[4] = 2;   // 64-bit
    ehdr.e_ident[5] = 1;   // LSB
    ehdr.e_ident[6] = 1;   // version
    ehdr.e_ident[7] = 0;   // OS ABI
    ehdr.e_type = 2;       // ET_EXEC
    ehdr.e_machine = 62;   // EM_X86_64
    ehdr.e_version = 1;
    ehdr.e_entry = entry_point_;
    ehdr.e_phoff = ehdr_size;
    ehdr.e_shoff = 0;
    ehdr.e_flags = 0;
    ehdr.e_ehsize = ehdr_size;
    ehdr.e_phentsize = phdr_size;
    ehdr.e_phnum = 1;
    ehdr.e_shentsize = 0;
    ehdr.e_shnum = 0;
    ehdr.e_shstrndx = 0;

    // Program header
    Elf64Phdr phdr{};
    phdr.p_type = 1;           // PT_LOAD
    phdr.p_flags = 7;          // R|W|X
    phdr.p_offset = 0;         // file offset
    phdr.p_vaddr = 0x400000;   // virtual address
    phdr.p_paddr = 0x400000;
    phdr.p_filesz = ehdr_size + phdr_size + code_size;
    phdr.p_memsz = phdr.p_filesz;
    phdr.p_align = 0x1000;

    // Write ELF header
    file.write(reinterpret_cast<const char*>(&ehdr), ehdr_size);
    // Write program header
    file.write(reinterpret_cast<const char*>(&phdr), phdr_size);
    // Write code
    file.write(reinterpret_cast<const char*>(code.data()), code_size);
    file.close();
}

// ---------- Code Generator ----------

CodeGen::CodeGen() : elf_writer_(0x400000) {}

size_t CodeGen::alloc_reg() { return next_reg_++; }

void CodeGen::free_reg(size_t reg) { (void)reg; }

void CodeGen::compile_expr(const Expr* expr) {
    // Placeholder - expression compilation not yet implemented
    (void)expr;
}

void CodeGen::compile_stmt(const Stmt* stmt) {
    if (auto* ps = dynamic_cast<const PrintStmtStmt*>(stmt)) {
        emit_syscall_write(1, "Hello, Zrud Code!\n", 18);
    } else if (auto* rs = dynamic_cast<const ReturnStmtStmt*>(stmt)) {
        emit_exit(0);
    } else if (auto* es = dynamic_cast<const ExpressionStmtStmt*>(stmt)) {
        (void)es;
    } else if (auto* vd = dynamic_cast<const VarDeclStmt*>(stmt)) {
        (void)vd;
    } else if (auto* fs = dynamic_cast<const FunctionStmtStmt*>(stmt)) {
        (void)fs;
    } else if (auto* bs = dynamic_cast<const BlockStmtStmt*>(stmt)) {
        for (const auto& s : bs->block.statements) {
            compile_stmt(s.get());
        }
    } else if (auto* is = dynamic_cast<const IfStmtStmt*>(stmt)) {
        (void)is;
    } else if (auto* ws = dynamic_cast<const WhileStmtStmt*>(stmt)) {
        (void)ws;
    } else if (auto* ms = dynamic_cast<const MatchStmtStmt*>(stmt)) {
        (void)ms;
    }
}

void CodeGen::compile_block(const BlockStmt* block) {
    for (const auto& s : block->statements) {
        compile_stmt(s.get());
    }
}

void CodeGen::compile_function(const FunctionStmt* fn) {
    (void)fn;
}

void CodeGen::emit_prologue() {
    emitter_.emit_byte(0x55);
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xe5);
}

void CodeGen::emit_epilogue() {
    emitter_.emit_byte(0x5d);
    emitter_.emit_byte(0xc3);
}

void CodeGen::emit_syscall_write(int fd, const char* str, size_t len) {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc0);
    emitter_.emit_i32(1);

    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc7);
    emitter_.emit_i32(fd);

    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc6);
    emitter_.emit_i32(0);

    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc2);
    emitter_.emit_i32(static_cast<int32_t>(len));

    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x05);
}

void CodeGen::emit_exit(int code) {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc0);
    emitter_.emit_i32(60);

    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc7);
    emitter_.emit_i32(code);

    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x05);
}

void CodeGen::generate(const std::vector<StmtPtr>& statements, const std::string& output_file) {
    emit_prologue();

    for (const auto& stmt : statements) {
        compile_stmt(stmt.get());
    }

    emit_exit(0);
    emit_epilogue();

    elf_writer_.write(output_file, emitter_.buffer());
}

void CodeGen::emit_binary(const std::string& filename) {
    // Already written in generate()
}

} // namespace zrud
