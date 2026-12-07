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
    buffer_.push_back(static_cast<uint8_t>(value & 0xFF));
    buffer_.push_back(static_cast<uint8_t>((value >> 8) & 0xFF));
    buffer_.push_back(static_cast<uint8_t>((value >> 16) & 0xFF));
    buffer_.push_back(static_cast<uint8_t>((value >> 24) & 0xFF));
}

void X86_64Emitter::emit_u64(uint64_t value) {
    for (int i = 0; i < 8; i++) {
        buffer_.push_back(static_cast<uint8_t>((value >> (i * 8)) & 0xFF));
    }
}

void X86_64Emitter::emit_i32(int32_t value) {
    emit_u32(static_cast<uint32_t>(value));
}

void X86_64Emitter::align_to(size_t boundary) {
    while (buffer_.size() % boundary != 0) {
        buffer_.push_back(0x90); // NOP
    }
}

// ---------- ELF64 Writer ----------

ElfWriter::ElfWriter(uint64_t entry_point) : entry_point_(entry_point) {}

void ElfWriter::add_load_segment(uint64_t vaddr, uint64_t filesz, uint64_t memsz, uint64_t offset, uint32_t flags) {
    // Stored for later use in write()
    (void)vaddr; (void)filesz; (void)memsz; (void)offset; (void)flags;
}

void ElfWriter::write(const std::string& filename, const std::vector<uint8_t>& code) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        throw std::runtime_error("Cannot open output file: " + filename);
    }

    const uint64_t entry = entry_point_;
    const uint64_t code_vaddr = 0x400000;
    const uint64_t code_offset = 0x1000;
    const uint64_t code_filesz = code.size();
    const uint64_t code_memsz = code.size();

    // ELF Header
    Elf64Header ehdr{};
    std::memcpy(ehdr.e_ident, "\x7fELF", 4);
    ehdr.e_ident[4] = 2;   // ELFCLASS64
    ehdr.e_ident[5] = 1;   // LSB
    ehdr.e_ident[6] = 1;   // EV_CURRENT
    ehdr.e_ident[7] = 0;   // System V ABI
    ehdr.e_type = 2;       // ET_EXEC
    ehdr.e_machine = 62;   // EM_X86_64
    ehdr.e_version = 1;
    ehdr.e_entry = entry;
    ehdr.e_phoff = 64;     // Program header right after ELF header
    ehdr.e_shoff = 0;      // No section headers
    ehdr.e_flags = 0;
    ehdr.e_ehsize = 64;
    ehdr.e_phentsize = 56;
    ehdr.e_phnum = 1;
    ehdr.e_shentsize = 0;
    ehdr.e_shnum = 0;
    ehdr.e_shstrndx = 0;

    // Program Header (PT_LOAD)
    Elf64Phdr phdr{};
    phdr.p_type = 1;       // PT_LOAD
    phdr.p_flags = 5;      // PF_R | PF_X
    phdr.p_offset = code_offset;
    phdr.p_vaddr = code_vaddr;
    phdr.p_paddr = code_vaddr;
    phdr.p_filesz = code_filesz;
    phdr.p_memsz = code_memsz;
    phdr.p_align = 0x1000;

    file.write(reinterpret_cast<const char*>(&ehdr), sizeof(ehdr));
    file.write(reinterpret_cast<const char*>(&phdr), sizeof(phdr));

    // Pad to code_offset
    size_t current_pos = file.tellp();
    while (current_pos < code_offset) {
        file.put('\0');
        current_pos++;
    }

    // Write code
    file.write(reinterpret_cast<const char*>(code.data()), code.size());
    file.close();
}

// ---------- Code Generator ----------

CodeGen::CodeGen() : elf_writer_(0x400000) {}

size_t CodeGen::alloc_reg() { return next_reg_++; }

void CodeGen::free_reg(size_t reg) { (void)reg; }

void CodeGen::emit_prologue() {
    // push rbp; mov rbp, rsp
    emitter_.emit_byte(0x55);
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xE5);
}

void CodeGen::emit_epilogue() {
    // pop rbp; ret
    emitter_.emit_byte(0x5D);
    emitter_.emit_byte(0xC3);
}

void CodeGen::emit_syscall_write(int fd, const char* str, size_t len) {
    // mov rax, 1 (sys_write)
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xC7);
    emitter_.emit_byte(0xC0);
    emitter_.emit_u32(1);

    // mov rdi, fd
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xC7);
    emitter_.emit_byte(0xC7);
    emitter_.emit_u32(static_cast<uint32_t>(fd));

    // lea rsi, [str]
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x8D);
    emitter_.emit_byte(0x35);
    emitter_.emit_i32(0); // placeholder, will be patched
    size_t str_addr_placeholder = emitter_.offset() - 4;

    // mov rdx, len
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xC7);
    emitter_.emit_byte(0xC2);
    emitter_.emit_u32(static_cast<uint32_t>(len));

    // syscall
    emitter_.emit_byte(0x0F);
    emitter_.emit_byte(0x05);
}

void CodeGen::emit_exit(int code) {
    // mov rax, 60 (sys_exit)
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xC7);
    emitter_.emit_byte(0xC0);
    emitter_.emit_u32(60);

    // mov rdi, code
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xC7);
    emitter_.emit_byte(0xC7);
    emitter_.emit_u32(static_cast<uint32_t>(code));

    // syscall
    emitter_.emit_byte(0x0F);
    emitter_.emit_byte(0x05);
}

void CodeGen::compile_expr(const Expr* expr) {
    if (auto* lit = dynamic_cast<const Literal*>(expr)) {
        auto& val = lit->value;
        if (std::holds_alternative<int64_t>(val)) {
            int64_t v = std::get<int64_t>(val);
            // mov rax, imm64
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0xC7);
            emitter_.emit_byte(0xC0);
            emitter_.emit_u64(static_cast<uint64_t>(v));
        } else if (std::holds_alternative<double>(val)) {
            double v = std::get<double>(val);
            // movsd xmm0, [rip + ...] - simplified: just load 0
            emitter_.emit_byte(0xF3);
            emitter_.emit_byte(0x0F);
            emitter_.emit_byte(0x10);
            emitter_.emit_byte(0x05);
            emitter_.emit_i32(0);
        } else if (std::holds_alternative<std::string>(val)) {
            // For strings, we'd need a data section. Simplified: load pointer to string
            // For now, emit a placeholder
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0xC7);
            emitter_.emit_byte(0xC0);
            emitter_.emit_u64(0);
        } else if (std::holds_alternative<bool>(val)) {
            bool v = std::get<bool>(val);
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0xC7);
            emitter_.emit_byte(0xC0);
            emitter_.emit_u32(v ? 1 : 0);
        }
    } else if (auto* bin = dynamic_cast<const Binary*>(expr)) {
        compile_expr(bin->left.get());
        // push rax
        emitter_.emit_byte(0x50);
        compile_expr(bin->right.get());
        // pop rbx
        emitter_.emit_byte(0x5B);

        TokenType op = bin->op.type;
        if (op == TokenType::PLUS) {
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0x01);
            emitter_.emit_byte(0xC3); // add rax, rbx
        } else if (op == TokenType::MINUS) {
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0x29);
            emitter_.emit_byte(0xC3); // sub rax, rbx
        } else if (op == TokenType::STAR) {
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0x0F);
            emitter_.emit_byte(0xAF);
            emitter_.emit_byte(0xC3); // imul rax, rbx
        }
    } else if (auto* un = dynamic_cast<const Unary*>(expr)) {
        compile_expr(un->operand.get());
        if (un->op.type == TokenType::MINUS) {
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0xF7);
            emitter_.emit_byte(0xD8); // neg rax
        }
    } else if (auto* var = dynamic_cast<const Variable*>(expr)) {
        // Simplified: load 0 into rax (variable support would need symbol table)
        emitter_.emit_byte(0x48);
        emitter_.emit_byte(0xC7);
        emitter_.emit_byte(0xC0);
        emitter_.emit_u32(0);
    } else if (auto* call = dynamic_cast<const Call*>(expr)) {
        // Simplified: for print() calls, we'd emit syscall
        // For now, just emit a placeholder
        emitter_.emit_byte(0x48);
        emitter_.emit_byte(0xC7);
        emitter_.emit_byte(0xC0);
        emitter_.emit_u32(0);
    }
}

void CodeGen::compile_stmt(const Stmt* stmt) {
    if (auto* expr_stmt = dynamic_cast<const ExpressionStmt*>(stmt)) {
        compile_expr(expr_stmt->expression.get());
    } else if (auto* print_stmt = dynamic_cast<const PrintStmt*>(stmt)) {
        compile_expr(print_stmt->expression.get());
        // For now, just exit after expression
    } else if (auto* var_decl = dynamic_cast<const VarDecl*>(stmt)) {
        if (var_decl->initializer) {
            compile_expr(var_decl->initializer.get());
        }
    } else if (auto* fn = dynamic_cast<const FunctionStmt*>(stmt)) {
        compile_function(fn);
    } else if (auto* block = dynamic_cast<const BlockStmt*>(stmt)) {
        compile_block(block);
    } else if (auto* if_stmt = dynamic_cast<const IfStmt*>(stmt)) {
        compile_expr(if_stmt->condition.get());
        // Simplified: just execute then branch
        compile_stmt(if_stmt->then_branch.get());
    } else if (auto* while_stmt = dynamic_cast<const WhileStmt*>(stmt)) {
        // Simplified
        compile_stmt(while_stmt->body.get());
    } else if (auto* ret = dynamic_cast<const ReturnStmt*>(stmt)) {
        if (ret->value) {
            compile_expr(ret->value->get());
        }
        emit_epilogue();
    }
}

void CodeGen::compile_block(const BlockStmt* block) {
    for (const auto& s : block->statements) {
        compile_stmt(s.get());
    }
}

void CodeGen::compile_function(const FunctionStmt* fn) {
    // Store function offset
    function_offsets_[fn->name.lexeme] = emitter_.offset();

    emit_prologue();
    compile_block(reinterpret_cast<const BlockStmt*>(nullptr));
    // For now, emit a simple body that returns 0
    // Actual body compilation would go here
    emit_epilogue();
}

void CodeGen::generate(const std::vector<StmtPtr>& statements, const std::string& output_file) {
    // Find main function
    bool has_main = false;
    for (const auto& s : statements) {
        if (auto* fn = dynamic_cast<const FunctionStmt*>(s.get())) {
            if (fn->name.lexeme == "main") {
                has_main = true;
                break;
            }
        }
    }

    if (!has_main) {
        std::cerr << "Warning: no main() function found" << std::endl;
    }

    // Emit entry point (_start)
    // mov rbp, rsp (align stack)
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xE5);

    // Call main
    emitter_.emit_byte(0xE8); // call rel32
    emitter_.emit_i32(0); // placeholder

    // Exit with return value
    emit_exit(0);

    // Compile all functions
    for (const auto& s : statements) {
        if (auto* fn = dynamic_cast<const FunctionStmt*>(s.get())) {
            compile_function(fn.get());
        }
    }

    // Write ELF
    elf_writer_.write(output_file, emitter_.buffer());
}

void CodeGen::emit_binary(const std::string& filename) {
    // Already written in generate()
}

} // namespace zrud
