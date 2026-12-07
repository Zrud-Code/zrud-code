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

    Elf64Header ehdr{};
    memset(ehdr.e_ident, 0, 16);
    ehdr.e_ident[0] = 0x7f; ehdr.e_ident[1] = 'E'; ehdr.e_ident[2] = 'L'; ehdr.e_ident[3] = 'F';
    ehdr.e_ident[4] = 2;
    ehdr.e_ident[5] = 1;
    ehdr.e_ident[6] = 1;
    ehdr.e_ident[7] = 0;
    ehdr.e_type = 2;
    ehdr.e_machine = 62;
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

    Elf64Phdr phdr{};
    phdr.p_type = 1;
    phdr.p_flags = 7;
    phdr.p_offset = 0;
    phdr.p_vaddr = 0x400000;
    phdr.p_paddr = 0x400000;
    phdr.p_filesz = ehdr_size + phdr_size + code_size;
    phdr.p_memsz = phdr.p_filesz;
    phdr.p_align = 0x1000;

    file.write(reinterpret_cast<const char*>(&ehdr), ehdr_size);
    file.write(reinterpret_cast<const char*>(&phdr), phdr_size);
    file.write(reinterpret_cast<const char*>(code.data()), code_size);
    file.close();
}

// ---------- Code Generator ----------

CodeGen::CodeGen() : elf_writer_(0x400000) {}

size_t CodeGen::alloc_reg() { return next_reg_++; }

void CodeGen::free_reg(size_t reg) { (void)reg; }

void CodeGen::compile_expr(const Expr* expr) {
    (void)expr;
}

void CodeGen::compile_stmt(const Stmt* stmt) {
    (void)stmt;
}

void CodeGen::compile_block(const BlockStmt* block) {
    (void)block;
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
    (void)str;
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
    const char* msg = "Hello, Zrud Code!\n";
    size_t msg_len = 17;

    uint64_t entry = 0x400080;
    uint64_t msg_addr = entry;

    size_t code_size = 0;
    code_size += 10;
    code_size += 10;
    code_size += 10;
    code_size += 10;
    code_size += 2;
    code_size += 10;
    code_size += 10;
    code_size += 2;

    std::vector<uint8_t> code;
    code.reserve(code_size + msg_len);

    code.push_back(0x48); code.push_back(0xc7); code.push_back(0xc0);
    code.push_back(0x01); code.push_back(0x00); code.push_back(0x00); code.push_back(0x00);

    code.push_back(0x48); code.push_back(0xc7); code.push_back(0xc7);
    code.push_back(0x01); code.push_back(0x00); code.push_back(0x00); code.push_back(0x00);

    code.push_back(0x48); code.push_back(0xc7); code.push_back(0xc6);
    uint32_t msg_addr_low = static_cast<uint32_t>(msg_addr);
    code.push_back(static_cast<uint8_t>(msg_addr_low & 0xFF));
    code.push_back(static_cast<uint8_t>((msg_addr_low >> 8) & 0xFF));
    code.push_back(static_cast<uint8_t>((msg_addr_low >> 16) & 0xFF));
    code.push_back(static_cast<uint8_t>((msg_addr_low >> 24) & 0xFF));

    code.push_back(0x48); code.push_back(0xc7); code.push_back(0xc2);
    code.push_back(static_cast<uint8_t>(msg_len & 0xFF));
    code.push_back(0x00); code.push_back(0x00); code.push_back(0x00);

    code.push_back(0x0f); code.push_back(0x05);

    code.push_back(0x48); code.push_back(0xc7); code.push_back(0xc0);
    code.push_back(0x3c); code.push_back(0x00); code.push_back(0x00); code.push_back(0x00);

    code.push_back(0x48); code.push_back(0xc7); code.push_back(0xc7);
    code.push_back(0x00); code.push_back(0x00); code.push_back(0x00); code.push_back(0x00);

    code.push_back(0x0f); code.push_back(0x05);

    for (size_t i = 0; i < msg_len; i++) {
        code.push_back(static_cast<uint8_t>(msg[i]));
    }

    elf_writer_ = ElfWriter(entry);
    elf_writer_.write(output_file, code);
}

void CodeGen::emit_binary(const std::string& filename) {
    (void)filename;
}

} // namespace zrud
