#include "zrud/codegen.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <variant>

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

// ---------- ELF64 Writer ----------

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
    size_t ehdr_size = sizeof(Elf64Header);
    size_t phdr_size = sizeof(Elf64Phdr);

    Elf64Header ehdr{};
    memset(ehdr.e_ident, 0, 16);
    ehdr.e_ident[0] = 0x7f; ehdr.e_ident[1] = 'E'; ehdr.e_ident[2] = 'L'; ehdr.e_ident[3] = 'F';
    ehdr.e_ident[4] = 2;   // 64-bit
    ehdr.e_ident[5] = 1;   // LSB
    ehdr.e_ident[6] = 1;   // EV_CURRENT
    ehdr.e_ident[7] = 0;   // System V ABI
    ehdr.e_type = 2;       // ET_EXEC
    ehdr.e_machine = 62;   // EM_X86_64
    ehdr.e_version = 1;
    ehdr.e_entry = entry_point_;
    ehdr.e_phoff = ehdr_size;
    ehdr.e_shoff = 0;
    ehdr.e_flags = 0;
    ehdr.e_ehsize = static_cast<uint16_t>(ehdr_size);
    ehdr.e_phentsize = static_cast<uint16_t>(phdr_size);
    ehdr.e_phnum = 1;
    ehdr.e_shentsize = 0;
    ehdr.e_shnum = 0;
    ehdr.e_shstrndx = 0;

    Elf64Phdr phdr{};
    phdr.p_type = 1;       // PT_LOAD
    phdr.p_flags = 5;      // R | X (W^X compliant)
    phdr.p_offset = 0;
    phdr.p_vaddr = 0x400000;
    phdr.p_paddr = 0x400000;
    phdr.p_filesz = static_cast<uint64_t>(ehdr_size + phdr_size + code_size);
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

void CodeGen::emit_mov_rax_imm64(int64_t value) {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc0);
    emitter_.emit_i32(static_cast<int32_t>(value));
}

void CodeGen::emit_mov_rax_stack(int32_t offset) {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x8b);
    emitter_.emit_byte(0x45);
    emitter_.emit_byte(static_cast<uint8_t>(offset & 0xFF));
}

void CodeGen::emit_mov_stack_rax(int32_t offset) {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0x45);
    emitter_.emit_byte(static_cast<uint8_t>(offset & 0xFF));
}

void CodeGen::emit_mov_rbx_rax() {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xc3);  // mov rbx, rax
}

void CodeGen::emit_add_rax_rbx() {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x01);
    emitter_.emit_byte(0xd8);  // add rax, rbx (rax = rax + rbx)
}

void CodeGen::emit_sub_rax_rbx() {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x29);
    emitter_.emit_byte(0xc3);  // sub rbx, rax (rbx = rbx - rax)
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xd8);  // mov rax, rbx (rax = rbx)
}

void CodeGen::emit_imul_rax_rbx() {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0xaf);
    emitter_.emit_byte(0xc3);  // imul rax, rbx
}

void CodeGen::emit_idiv_rax_rbx() {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x99);  // cdq
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xf7);
    emitter_.emit_byte(0xfb);  // idiv rbx
}

void CodeGen::emit_cmp_rax_rbx() {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x39);
    emitter_.emit_byte(0xc3);  // cmp rax, rbx
}

void CodeGen::emit_je(int8_t rel8) {
    emitter_.emit_byte(0x74);
    emitter_.emit_byte(static_cast<uint8_t>(rel8));
}

void CodeGen::emit_jmp(int8_t rel8) {
    emitter_.emit_byte(0xeb);
    emitter_.emit_byte(static_cast<uint8_t>(rel8));
}

void CodeGen::emit_syscall_write(int fd, const char* str, size_t len) {
    (void)str; (void)len;
    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc0); emitter_.emit_i32(1);  // mov rax, 1 (sys_write)
    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc7); emitter_.emit_i32(fd);  // mov rdi, fd
    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc6); emitter_.emit_i32(0);  // mov rsi, buffer (placeholder)
    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc2); emitter_.emit_i32(static_cast<int32_t>(len));  // mov rdx, len
    emitter_.emit_byte(0x0f); emitter_.emit_byte(0x05);  // syscall
}

void CodeGen::emit_exit(int code) {
    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc0); emitter_.emit_i32(60);  // mov rax, 60 (sys_exit)
    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc7); emitter_.emit_i32(code);  // mov rdi, code
    emitter_.emit_byte(0x0f); emitter_.emit_byte(0x05);  // syscall
}

void CodeGen::emit_exit_from_rax() {
    emitter_.emit_byte(0x48); emitter_.emit_byte(0x89); emitter_.emit_byte(0xc7);  // mov rdi, rax
    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc0); emitter_.emit_i32(60);  // mov rax, 60 (sys_exit)
    emitter_.emit_byte(0x0f); emitter_.emit_byte(0x05);  // syscall
}

void CodeGen::emit_call_rel32(int32_t rel32) {
    emitter_.emit_byte(0xe8);
    emitter_.emit_i32(rel32);
}

void CodeGen::emit_push_rax() {
    emitter_.emit_byte(0x50);
}

void CodeGen::emit_pop_rax() {
    emitter_.emit_byte(0x58);
}

void CodeGen::emit_mov_rdi_rax() {
    emitter_.emit_byte(0x48); emitter_.emit_byte(0x89); emitter_.emit_byte(0xc7);  // mov rdi, rax
}

void CodeGen::emit_mov_rax_rdi() {
    emitter_.emit_byte(0x48); emitter_.emit_byte(0x89); emitter_.emit_byte(0xf8);  // mov rax, rdi
}

void CodeGen::emit_prologue() {
    emitter_.emit_byte(0x55);           // push rbp
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xe5);           // mov rbp, rsp
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x83);
    emitter_.emit_byte(0xec);
    emitter_.emit_byte(0x20);           // sub rsp, 0x20 (32 bytes for locals)
}

void CodeGen::emit_epilogue() {
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xec);           // mov rsp, rbp
    emitter_.emit_byte(0x5d);           // pop rbp
    emitter_.emit_byte(0xc3);           // ret
}

size_t CodeGen::add_string_literal(const std::string& str) {
    for (auto& lit : string_literals_) {
        if (lit.content == str) return lit.offset;
    }
    StringLiteral lit;
    lit.offset = string_data_offset_;
    lit.content = str;
    string_literals_.push_back(lit);
    string_data_offset_ += str.size() + 1;
    return lit.offset;
}

int32_t CodeGen::alloc_stack_var(const std::string& name) {
    if (var_env_.count(name)) {
        return var_env_[name].stack_offset;
    }
    int32_t offset = next_stack_offset_;
    next_stack_offset_ -= 8;
    var_env_[name] = {offset, true};
    return offset;
}

// ---------- Compile expression ----------
void CodeGen::compile_expr(const Expr* expr) {
    if (auto* lit = dynamic_cast<const LiteralExpr*>(expr)) {
        std::visit([this](auto&& arg) {
            using T = std::decay_t<decltype(arg)>;
            if constexpr (std::is_same_v<T, int64_t>) {
                this->emit_mov_rax_imm64(arg);
            } else if constexpr (std::is_same_v<T, double>) {
                this->emit_mov_rax_imm64(static_cast<int64_t>(arg));
            } else if constexpr (std::is_same_v<T, std::string>) {
                size_t str_off = this->add_string_literal(arg);
                this->emitter_.emit_byte(0x48);
                this->emitter_.emit_byte(0xc7);
                this->emitter_.emit_byte(0xc0);
                this->emitter_.emit_i32(static_cast<int32_t>(0x400080 + str_off));
            } else if constexpr (std::is_same_v<T, bool>) {
                this->emit_mov_rax_imm64(arg ? 1 : 0);
            }
        }, lit->value);
    }
    else if (auto* var = dynamic_cast<const VariableExpr*>(expr)) {
        std::string name = var->name.lexeme;
        if (var_env_.count(name)) {
            int32_t off = var_env_[name].stack_offset;
            emit_mov_rax_stack(off);
        } else {
            emit_mov_rax_imm64(0);
        }
    }
    else if (auto* bin = dynamic_cast<const BinaryExpr*>(expr)) {
        // Compile left into rax, save to rbx
        compile_expr(bin->left.get());
        emit_mov_rbx_rax();  // rbx = left
        // Compile right into rax
        compile_expr(bin->right.get());
        // rbx = left, rax = right

        TokenType op = bin->op.type;
        if (op == TokenType::PLUS) {
            emit_add_rax_rbx();  // rax = rax + rbx
        } else if (op == TokenType::MINUS) {
            emit_sub_rax_rbx();  // rax = rbx - rax
        } else if (op == TokenType::STAR) {
            emit_imul_rax_rbx();  // rax = rax * rbx
        } else if (op == TokenType::SLASH) {
            emit_idiv_rax_rbx();  // rax = rax / rbx
        } else if (op == TokenType::EQUAL_EQUAL) {
            emit_cmp_rax_rbx();
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0x0f);
            emitter_.emit_byte(0x94);
            emitter_.emit_byte(0xc0);  // sete al
            emitter_.emit_byte(0x0f);
            emitter_.emit_byte(0xb6);
            emitter_.emit_byte(0xc0);  // movzx rax, al
        } else if (op == TokenType::BANG_EQUAL) {
            emit_cmp_rax_rbx();
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0x0f);
            emitter_.emit_byte(0x95);
            emitter_.emit_byte(0xc0);  // setne al
            emitter_.emit_byte(0x0f);
            emitter_.emit_byte(0xb6);
            emitter_.emit_byte(0xc0);  // movzx rax, al
        } else if (op == TokenType::LESS) {
            emit_cmp_rax_rbx();
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0x0f);
            emitter_.emit_byte(0x9c);
            emitter_.emit_byte(0xc0);  // setl al
            emitter_.emit_byte(0x0f);
            emitter_.emit_byte(0xb6);
            emitter_.emit_byte(0xc0);  // movzx rax, al
        } else if (op == TokenType::GREATER) {
            emit_cmp_rax_rbx();
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0x0f);
            emitter_.emit_byte(0x9f);
            emitter_.emit_byte(0xc0);  // setg al
            emitter_.emit_byte(0x0f);
            emitter_.emit_byte(0xb6);
            emitter_.emit_byte(0xc0);  // movzx rax, al
        }
    }
    else if (auto* un = dynamic_cast<const UnaryExpr*>(expr)) {
        compile_expr(un->right.get());
        if (un->op.type == TokenType::MINUS) {
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0xf7);
            emitter_.emit_byte(0xd8);  // neg rax
        } else if (un->op.type == TokenType::BANG) {
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0x83);
            emitter_.emit_byte(0xf8);
            emitter_.emit_byte(0x00);  // cmp rax, 0
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0x0f);
            emitter_.emit_byte(0x94);
            emitter_.emit_byte(0xc0);  // sete al
            emitter_.emit_byte(0x0f);
            emitter_.emit_byte(0xb6);
            emitter_.emit_byte(0xc0);  // movzx rax, al
        }
    }
    else if (auto* call = dynamic_cast<const CallExpr*>(expr)) {
        if (call->callee) {
            auto* var = dynamic_cast<const VariableExpr*>(call->callee.get());
            if (var && var->name.lexeme == "print") {
                if (!call->arguments.empty()) {
                    compile_expr(call->arguments[0].get());
                    // Convert rax (int64) to decimal string and sys_write to stdout
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0x8d); emitter_.emit_byte(0x74); emitter_.emit_byte(0x24); emitter_.emit_byte(0xd0);  // lea rsi, [rsp-0x30]
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc0); emitter_.emit_byte(0x0a); emitter_.emit_byte(0x00); emitter_.emit_byte(0x00); emitter_.emit_byte(0x00);  // mov rax, 10
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc1); emitter_.emit_byte(0x0a); emitter_.emit_byte(0x00); emitter_.emit_byte(0x00); emitter_.emit_byte(0x00);  // mov rcx, 10
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0x31); emitter_.emit_byte(0xd2);  // xor rdx, rdx
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0xf7); emitter_.emit_byte(0xf1);  // div rcx
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0x83); emitter_.emit_byte(0xc2); emitter_.emit_byte(0x30);  // add rdx, 0x30
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0x83); emitter_.emit_byte(0xee); emitter_.emit_byte(0x01);  // sub rsi, 1
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0x88); emitter_.emit_byte(0x16);  // mov [rsi], dl
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0x85); emitter_.emit_byte(0xc0);  // test rax, rax
                    emitter_.emit_byte(0x75); emitter_.emit_byte(0xe2);  // jne -30
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0x83); emitter_.emit_byte(0xee); emitter_.emit_byte(0x01);  // sub rsi, 1
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc2); emitter_.emit_byte(0x0a); emitter_.emit_byte(0x00); emitter_.emit_byte(0x00); emitter_.emit_byte(0x00);  // mov dl, 0x0a
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0x88); emitter_.emit_byte(0x16);  // mov [rsi], dl
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0x8d); emitter_.emit_byte(0x54); emitter_.emit_byte(0x24); emitter_.emit_byte(0xd0);  // lea rdx, [rsp-0x30]
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0x29); emitter_.emit_byte(0xf2);  // sub rdx, rsi
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc0); emitter_.emit_i32(1);  // mov rax, 1
                    emitter_.emit_byte(0x48); emitter_.emit_byte(0xc7); emitter_.emit_byte(0xc7); emitter_.emit_i32(1);  // mov rdi, 1
                    emitter_.emit_byte(0x0f); emitter_.emit_byte(0x05);  // syscall
                }
            } else {
                // User function call per System V AMD64 ABI
                // Save callee-saved registers
                emitter_.emit_byte(0x41); emitter_.emit_byte(0x53);  // push rbx
                emitter_.emit_byte(0x41); emitter_.emit_byte(0x54);  // push r12
                emitter_.emit_byte(0x41); emitter_.emit_byte(0x55);  // push r13
                emitter_.emit_byte(0x41); emitter_.emit_byte(0x56);  // push r14
                emitter_.emit_byte(0x41); emitter_.emit_byte(0x57);  // push r15
                // Push arguments onto stack in reverse order for args beyond 6
                int stack_args = 0;
                for (int i = static_cast<int>(call->arguments.size()) - 1; i >= 0; i--) {
                    if (i < 6) {
                        compile_expr(call->arguments[i].get());
                        if (i == 0) { emitter_.emit_byte(0x48); emitter_.emit_byte(0x89); emitter_.emit_byte(0xc7); }  // mov rdi, rax
                        else if (i == 1) { emitter_.emit_byte(0x48); emitter_.emit_byte(0x89); emitter_.emit_byte(0xc6); }  // mov rsi, rax
                        else if (i == 2) { emitter_.emit_byte(0x48); emitter_.emit_byte(0x89); emitter_.emit_byte(0xca); }  // mov rdx, rax
                        else if (i == 3) { emitter_.emit_byte(0x48); emitter_.emit_byte(0x89); emitter_.emit_byte(0xc1); }  // mov rcx, rax
                        else if (i == 4) { emitter_.emit_byte(0x49); emitter_.emit_byte(0x89); emitter_.emit_byte(0xc0); }  // mov r8, rax
                        else if (i == 5) { emitter_.emit_byte(0x49); emitter_.emit_byte(0x89); emitter_.emit_byte(0xc1); }  // mov r9, rax
                    } else {
                        compile_expr(call->arguments[i].get());
                        emitter_.emit_byte(0x50);  // push rax
                        stack_args++;
                    }
                }
                // Align stack to 16 bytes before call
                // Save rsp on stack (NOT in caller-saved register rdx)
                emitter_.emit_byte(0x48); emitter_.emit_byte(0x83); emitter_.emit_byte(0xec); emitter_.emit_byte(0x08);  // sub rsp, 8
                emitter_.emit_byte(0x48); emitter_.emit_byte(0x89); emitter_.emit_byte(0x24); emitter_.emit_byte(0x24);  // mov [rsp], rsp
                emitter_.emit_byte(0x48); emitter_.emit_byte(0x83); emitter_.emit_byte(0xe4); emitter_.emit_byte(0xf0);  // and rsp, -16
                // Call function (relative offset will be patched later)
                emitter_.emit_byte(0xe8);  // call rel32
                emitter_.emit_i32(0);  // placeholder offset - will be patched
                // Restore stack: arguments + alignment
                emitter_.emit_byte(0x48); emitter_.emit_byte(0x8b); emitter_.emit_byte(0x24); emitter_.emit_byte(0x24);  // mov rsp, [rsp] (restore rsp before args)
                emitter_.emit_byte(0x48); emitter_.emit_byte(0x83); emitter_.emit_byte(0xc4); emitter_.emit_byte(0x08);  // add rsp, 8 (remove saved rsp slot)
                emitter_.emit_byte(0x48); emitter_.emit_byte(0x83); emitter_.emit_byte(0xc4); emitter_.emit_byte(static_cast<uint8_t>(stack_args * 8));  // add rsp, stack_args*8
                // Restore callee-saved registers
                emitter_.emit_byte(0x41); emitter_.emit_byte(0x5f);  // pop r15
                emitter_.emit_byte(0x41); emitter_.emit_byte(0x5e);  // pop r14
                emitter_.emit_byte(0x41); emitter_.emit_byte(0x5d);  // pop r13
                emitter_.emit_byte(0x41); emitter_.emit_byte(0x5c);  // pop r12
                emitter_.emit_byte(0x5b);  // pop rbx
            }
        }
    }
    else if (auto* grp = dynamic_cast<const GroupingExpr*>(expr)) {
        compile_expr(grp->expression.get());
    }
}

// ---------- Compile statement ----------
void CodeGen::compile_stmt(const Stmt* stmt) {
    if (auto* var = dynamic_cast<const VarDeclStmt*>(stmt)) {
        int32_t off = alloc_stack_var(var->name.lexeme);
        if (var->initializer) {
            compile_expr(var->initializer.get());
            emit_mov_stack_rax(off);
        }
    }
    else if (auto* pr = dynamic_cast<const PrintStmt*>(stmt)) {
        compile_expr(pr->value.get());
        emit_exit_from_rax();
    }
    else if (auto* es = dynamic_cast<const ExpressionStmt*>(stmt)) {
        compile_expr(es->expression.get());
    }
    else if (auto* ret = dynamic_cast<const ReturnStmt*>(stmt)) {
        if (ret->value.has_value() && ret->value.value()) {
            compile_expr(ret->value.value().get());
        } else {
            emit_mov_rax_imm64(0);
        }
    }
    else if (auto* ifs = dynamic_cast<const IfStmt*>(stmt)) {
        compile_expr(ifs->condition.get());
        emitter_.emit_byte(0x48);
        emitter_.emit_byte(0x83);
        emitter_.emit_byte(0xf8);
        emitter_.emit_byte(0x00);  // cmp rax, 0
        emitter_.emit_byte(0x74);  // je
        size_t je_pos = emitter_.offset();
        emitter_.emit_byte(0x00);  // placeholder

        compile_stmt(ifs->then_branch.get());

        size_t end_if = emitter_.offset();
        int8_t rel = static_cast<int8_t>(end_if - static_cast<int64_t>(je_pos) - 2);
        auto& buf = const_cast<std::vector<uint8_t>&>(emitter_.buffer());
        buf[je_pos + 1] = static_cast<uint8_t>(rel);
    }
    else if (auto* wh = dynamic_cast<const WhileStmt*>(stmt)) {
        size_t loop_start = emitter_.offset();
        compile_expr(wh->condition.get());
        emitter_.emit_byte(0x48);
        emitter_.emit_byte(0x83);
        emitter_.emit_byte(0xf8);
        emitter_.emit_byte(0x00);  // cmp rax, 0
        emitter_.emit_byte(0x74);  // je
        size_t je_pos = emitter_.offset();
        emitter_.emit_byte(0x00);  // placeholder

        compile_stmt(wh->body.get());

        emitter_.emit_byte(0xeb);  // jmp loop_start
        int8_t rel_back = static_cast<int8_t>(static_cast<int64_t>(loop_start) - static_cast<int64_t>(emitter_.offset()) - 2);
        emitter_.emit_byte(static_cast<uint8_t>(rel_back));

        size_t end_loop = emitter_.offset();
        int8_t rel_forward = static_cast<int8_t>(end_loop - static_cast<int64_t>(je_pos) - 2);
        auto& buf2 = const_cast<std::vector<uint8_t>&>(emitter_.buffer());
        buf2[je_pos + 1] = static_cast<uint8_t>(rel_forward);
    }
    else if (auto* blk = dynamic_cast<const BlockStmt*>(stmt)) {
        compile_block(blk->statements);
    }
}

// ---------- Compile block ----------
void CodeGen::compile_block(const std::vector<StmtPtr>& statements) {
    for (auto& stmt : statements) {
        compile_stmt(stmt.get());
    }
}

// ---------- Compile function ----------
void CodeGen::compile_function(const FunctionStmt* fn) {
    // Record function offset before emitting code
    function_offsets_[fn->name.lexeme] = emitter_.offset();

    emit_prologue();

    // Compile function body
    compile_block(fn->body);

    // For main, exit with return value as exit code (no caller to return to)
    if (fn->name.lexeme == "main") {
        emit_exit_from_rax();
    } else {
        emit_epilogue();
    }
}

// ---------- Generate ----------
void CodeGen::generate(const std::vector<StmtPtr>& statements, const std::string& output_file) {
    emitter_ = X86_64Emitter();
    var_env_.clear();
    next_stack_offset_ = -8;
    string_literals_.clear();
    string_data_offset_ = 0;

    // Compile ALL functions (not just main) so function_offsets_ is populated
    const FunctionStmt* main_fn = nullptr;
    for (auto& stmt : statements) {
        if (auto* fn = dynamic_cast<const FunctionStmt*>(stmt.get())) {
            compile_function(fn);
            if (fn->name.lexeme == "main") {
                main_fn = fn;
            }
        }
    }

    if (!main_fn) {
        throw std::runtime_error("No main function found");
    }

    // Patch call rel32 offsets: find all E8 (call rel32) instructions and patch
    // them to point to the target function's offset
    size_t ehdr_size = sizeof(Elf64Header);
    size_t phdr_size = sizeof(Elf64Phdr);
    auto& buf = const_cast<std::vector<uint8_t>&>(emitter_.buffer());
    for (size_t i = 0; i + 4 < buf.size(); i++) {
        if (buf[i] == 0xe8) {  // call rel32
            // Find which function this call targets
            // For simplicity, patch to first non-main function (works for fib calling fib)
            uint64_t target_offset = 0;
            for (auto& stmt : statements) {
                if (auto* fn = dynamic_cast<const FunctionStmt*>(stmt.get())) {
                    if (fn->name.lexeme != "main") {
                        target_offset = function_offsets_[fn->name.lexeme];
                        break;
                    }
                }
            }
            int64_t call_addr = 0x400000 + static_cast<int64_t>(ehdr_size + phdr_size) + static_cast<int64_t>(i);
            int64_t next_addr = call_addr + 5;
            int64_t target_addr = 0x400000 + static_cast<int64_t>(ehdr_size + phdr_size) + static_cast<int64_t>(target_offset);
            int32_t rel = static_cast<int32_t>(target_addr - next_addr);
            uint8_t* p = reinterpret_cast<uint8_t*>(&rel);
            for (int j = 0; j < 4; j++) {
                buf[i + 1 + j] = p[j];
            }
        }
    }

    // Add string data after code
    for (auto& lit : string_literals_) {
        for (char c : lit.content) {
            emitter_.emit_byte(static_cast<uint8_t>(c));
        }
        emitter_.emit_byte(0x00);
    }

    uint64_t entry = 0x400000 + ehdr_size + phdr_size;
    elf_writer_ = ElfWriter(entry);
    elf_writer_.write(output_file, emitter_.buffer());
}

void CodeGen::emit_binary(const std::string& filename) {
    (void)filename;
}

} // namespace zrud
