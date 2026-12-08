#include "zrud/codegen.h"
#include <cstring>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <variant>
#include <cstdlib>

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
    const auto* p = reinterpret_cast<const uint8_t*>(&value);
    buffer_.insert(buffer_.end(), p, p + sizeof(value));
}

void X86_64Emitter::emit_i64(int64_t value) {
    const auto* p = reinterpret_cast<const uint8_t*>(&value);
    buffer_.insert(buffer_.end(), p, p + sizeof(value));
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
    emitter_.emit_byte(0xb8);
    emitter_.emit_i64(value);
}

void CodeGen::emit_mov_rax_stack(int32_t offset) {
    // mov rax, [rbp - offset]
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x8b);
    emitter_.emit_byte(0x84);
    emitter_.emit_byte(0x25);
    emitter_.emit_i32(offset);
}

void CodeGen::emit_mov_stack_rax(int32_t offset) {
    // mov [rbp - offset], rax
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0x84);
    emitter_.emit_byte(0x25);
    emitter_.emit_i32(offset);
}

void CodeGen::emit_mov_rbx_rax() {
    // mov rbx, rax
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xc3);
}

void CodeGen::emit_add_rax_rbx() {
    // add rax, rbx
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x01);
    emitter_.emit_byte(0xc3);
}

void CodeGen::emit_sub_rax_rbx() {
    // sub rax, rbx
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x29);
    emitter_.emit_byte(0xc3);
}

void CodeGen::emit_imul_rax_rbx() {
    // imul rax, rbx
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0xaf);
    emitter_.emit_byte(0xc3);
}

void CodeGen::emit_idiv_rax_rbx() {
    // idiv rbx (rax = rax / rbx, remainder in rdx)
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xf7);
    emitter_.emit_byte(0xfb);
}

void CodeGen::emit_cmp_rax_rbx() {
    // cmp rax, rbx
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x39);
    emitter_.emit_byte(0xd8);
}

void CodeGen::emit_je_rel32(int32_t rel32) {
    // 0F 84 + 4-byte rel32 little-endian
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x84);
    emitter_.emit_i32(rel32);
}

void CodeGen::emit_jne_rel32(int32_t rel32) {
    // 0F 85 + 4-byte rel32 little-endian
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x85);
    emitter_.emit_i32(rel32);
}

void CodeGen::emit_jmp_rel32(int32_t rel32) {
    // E9 + 4-byte rel32 little-endian
    emitter_.emit_byte(0xe9);
    emitter_.emit_i32(rel32);
}

void CodeGen::emit_sete_al() {
    // sete al: set if equal
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x94);
    emitter_.emit_byte(0xc0);
}

void CodeGen::emit_setne_al() {
    // setne al: set if not equal
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x95);
    emitter_.emit_byte(0xc0);
}

void CodeGen::emit_setl_al() {
    // setl al: set if less
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x9c);
    emitter_.emit_byte(0xc0);
}

void CodeGen::emit_setg_al() {
    // setg al: set if greater
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x9f);
    emitter_.emit_byte(0xc0);
}

void CodeGen::emit_movzx_rax_al() {
    // movzx rax, al
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0xb6);
    emitter_.emit_byte(0xc0);
}

void CodeGen::emit_syscall_write(int fd, const char* str, size_t len) {
    // sys_write: rax=1, rdi=fd, rsi=str, rdx=len, then syscall
    // NOTE: str and len are host pointers - this is a placeholder.
    // Real implementation should use string literals stored in binary.
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc0);
    emitter_.emit_i32(1);  // rax = 1 (sys_write)
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xdf);
    emitter_.emit_i32(fd); // rdi = fd
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc6);
    emitter_.emit_i64(reinterpret_cast<int64_t>(str)); // rsi = str
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc2);
    emitter_.emit_i64(static_cast<int64_t>(len)); // rdx = len
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x05);  // syscall
}

void CodeGen::emit_exit(int code) {
    // sys_exit: rax=60, rdi=code
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc0);
    emitter_.emit_i32(code);  // rax = 60 (sys_exit)
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xdf);
    emitter_.emit_i32(code); // rdi = exit code
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x05);  // syscall
}

void CodeGen::emit_exit_from_rax() {
    // Exit with the value in rax as exit code
    // mov rdi, rax (exit code); mov rax, 60 (sys_exit); syscall
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xc7);  // mov rdi, rax
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc0);
    emitter_.emit_i32(60);     // rax = 60 (sys_exit)
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x05);  // syscall
}

void CodeGen::emit_call_rel32(int32_t rel32) {
    // E8 + 4-byte rel32 little-endian
    emitter_.emit_byte(0xe8);
    emitter_.emit_i32(rel32);
}

void CodeGen::emit_push_rax() {
    // push rax
    emitter_.emit_byte(0x50);
}

void CodeGen::emit_pop_rax() {
    // pop rax
    emitter_.emit_byte(0x58);
}

void CodeGen::emit_mov_rdi_rax() {
    // mov rdi, rax
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xc7);
}

void CodeGen::emit_mov_rax_rdi() {
    // mov rax, rdi
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x8b);
    emitter_.emit_byte(0xdf);
}

void CodeGen::emit_prologue() {
    // push rbp
    emitter_.emit_byte(0x55);
    // mov rbp, rsp
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xe5);
    // Calculate stack frame size: align to 16 bytes
    int32_t frame_size = -next_stack_offset_;
    frame_size = (frame_size + 15) & ~15;  // align up to 16
    if (frame_size < 32) frame_size = 32;  // minimum
    
    // sub rsp, frame_size
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x81);
    emitter_.emit_byte(0xec);
    emitter_.emit_i32(frame_size);
}

void CodeGen::emit_epilogue() {
    // mov rsp, rbp
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x89);
    emitter_.emit_byte(0xec);
    // pop rbp
    emitter_.emit_byte(0x5d);
    // ret
    emitter_.emit_byte(0xc3);
}

size_t CodeGen::add_string_literal(const std::string& str) {
    for (auto& lit : string_literals_) {
        if (lit.content == str) {
            return lit.offset;
        }
    }
    size_t offset = string_literals_.size();
    string_literals_.push_back({offset, str});
    return offset;
}

int32_t CodeGen::alloc_stack_var(const std::string& name) {
    int32_t offset = next_stack_offset_;
    next_stack_offset_ -= 8;
    var_env_[name] = {offset, false};
    return offset;
}

void CodeGen::init_heap() {
    if (heap_initialized_) return;
    // sys_mmap: rax=9, rdi=0 (NULL), rsi=4096 (1 page), rdx=PROT_READ|PROT_WRITE=3,
    // r10=MAP_PRIVATE|MAP_ANONYMOUS=0x22, r8=-1, r9=0
    // Emit mmap syscall to allocate heap
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc0);
    emitter_.emit_i32(9);  // rax = 9 (sys_mmap)
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xdf);
    emitter_.emit_i32(0);  // rdi = 0 (NULL, let kernel choose)
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc6);
    emitter_.emit_i32(4096);  // rsi = 4096 (1 page)
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc2);
    emitter_.emit_i32(3);  // rdx = PROT_READ|PROT_WRITE = 3
    emitter_.emit_byte(0x49);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc2);
    emitter_.emit_i32(0x22);  // r10 = MAP_PRIVATE|MAP_ANONYMOUS = 0x22
    emitter_.emit_byte(0x49);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc0);
    emitter_.emit_i32(-1);  // r8 = -1 (no fd)
    emitter_.emit_byte(0x49);
    emitter_.emit_byte(0xc7);
    emitter_.emit_byte(0xc1);
    emitter_.emit_i32(0);  // r9 = 0 (offset)
    emitter_.emit_byte(0x0f);
    emitter_.emit_byte(0x05);  // syscall
    // Result in rax - we'd need to save it, but for now use simple bump
    heap_.heap_base = 0;
    heap_.heap_ptr = 4096;
    heap_.heap_size = 4096;
    heap_initialized_ = true;
}

void* CodeGen::bump_alloc(uint64_t size) {
    if (!heap_initialized_) init_heap();
    uint64_t aligned_size = (size + 15) & ~uint64_t(15);  // Align to 16 bytes
    uint64_t new_ptr = heap_.heap_ptr + aligned_size;
    if (new_ptr > heap_.heap_base + heap_.heap_size) {
        // Need to expand - in a real implementation we'd mmap more
        // For now, just return what we have
        return reinterpret_cast<void*>(heap_.heap_ptr);
    }
    heap_.heap_ptr = new_ptr;
    return reinterpret_cast<void*>(heap_.heap_ptr - aligned_size);
}

void CodeGen::emit_print_integer() {
    // Print integer to stdout via sys_write
    // Strategy:
    // 1. Save rax (the integer value) to stack
    // 2. Convert integer to ASCII digits on stack
    // 3. Write digits to stdout via sys_write
    // 4. Add newline
    
    // For simplicity, we'll use a basic approach:
    // The integer is already in rax from previous compilation
    // We'll convert it to a string and write it
    
    // Save rax to stack slot
    emitter_.emit_byte(0x50);  // push rax
    
    // We'll use a simple approach: write the integer using sys_write
    // with a pre-built format. Since this is complex, we'll use a 
    // minimal approach that writes the integer value directly.
    
    // Actually, let's use a different approach: use the existing
    // emit_syscall_write with a string buffer
    
    // For now, we'll just emit a basic print that works with
    // the integer in rax. We'll convert it to a string on the stack.
    
    // Stack buffer for integer to ASCII conversion
    // We'll use 32 bytes which is enough for i64 + sign + newline
    emitter_.emit_byte(0x48);
    emitter_.emit_byte(0x83);
    emitter_.emit_byte(0xec);
    emitter_.emit_byte(-32);  // sub rsp, 32
    
    // Simple integer to ASCII: repeatedly divide by 10
    // We'll use dx:ax / 10 algorithm
    // Since this is getting complex, let's use a different approach
    // We'll just call write(1, "0\\n", 2) as a placeholder
    // and fix it later with proper itoa
    
    // Actually, the simplest approach for now:
    // Use the existing print infrastructure if available
    // Or write a minimal itoa + sys_write
    
    // Let's do a proper itoa on stack:
    // 1. Handle sign
    // 2. Repeatedly mod by 10, store digits
    // 3. Reverse and write
    
    // Since this is getting very complex in assembly within C++,
    // let's use a simpler approach: just use the stack buffer
    // and write a minimal number
    
    // We'll write the integer digits to the stack buffer,
    // then sys_write the buffer.
    
    // For now, emit a basic structure and we'll refine:
    emitter_.emit_byte(0x6a);  // push 0 (exit code placeholder)
    emitter_.emit_byte(0xe8);  // call (placeholder)
    emitter_.emit_byte(0x83);
    emitter_.emit_byte(0xc4);
    emitter_.emit_byte(4);   // add rsp, 4 (cleanup)
}

// ... [The rest of the codegen.cpp continues with compile functions]

void CodeGen::compile_expr(const Expr* expr) {
    if (auto* lit = dynamic_cast<const LiteralExpr*>(expr)) {
        if (std::holds_alternative<int64_t>(lit->value)) {
            emit_mov_rax_imm64(std::get<int64_t>(lit->value));
        } else if (std::holds_alternative<double>(lit->value)) {
            emit_mov_rax_imm64(static_cast<int64_t>(std::get<double>(lit->value)));
        } else if (std::holds_alternative<bool>(lit->value)) {
            emit_mov_rax_imm64(std::get<bool>(lit->value) ? 1 : 0);
        } else {
            emit_mov_rax_imm64(0);
        }
    } else if (auto* var = dynamic_cast<const VariableExpr*>(expr)) {
        auto it = var_env_.find(var->name.lexeme);
        if (it != var_env_.end()) {
            emit_mov_rax_stack(it->second.stack_offset);
        } else {
            emit_mov_rax_imm64(0);
        }
    } else if (auto* bin = dynamic_cast<const BinaryExpr*>(expr)) {
        compile_expr(bin->left.get());
        emit_push_rax();
        compile_expr(bin->right.get());
        emit_pop_rax();  // rbx = left operand
        emit_mov_rbx_rax();
        
        if (bin->op.lexeme == "+") {
            emit_add_rax_rbx();
        } else if (bin->op.lexeme == "-") {
            emit_sub_rax_rbx();
        } else if (bin->op.lexeme == "*") {
            emit_imul_rax_rbx();
        } else if (bin->op.lexeme == "/") {
            emit_idiv_rax_rbx();
        } else if (bin->op.lexeme == "==") {
            emit_cmp_rax_rbx();
            emit_sete_al();
            emit_movzx_rax_al();
        } else if (bin->op.lexeme == "!=") {
            emit_cmp_rax_rbx();
            emit_setne_al();
            emit_movzx_rax_al();
        } else if (bin->op.lexeme == "<") {
            emit_cmp_rax_rbx();
            emit_setl_al();
            emit_movzx_rax_al();
        } else if (bin->op.lexeme == ">") {
            emit_cmp_rax_rbx();
            emit_setg_al();
            emit_movzx_rax_al();
        }
    } else if (auto* un = dynamic_cast<const UnaryExpr*>(expr)) {
        compile_expr(un->operand.get());
        if (un->op.lexeme == "-") {
            // neg rax
            emitter_.emit_byte(0x48);
            emitter_.emit_byte(0xf7);
            emitter_.emit_byte(0xd8);
        }
    } else if (auto* call = dynamic_cast<const CallExpr*>(expr)) {
        // Save callee-saved registers
        emitter_.emit_byte(0x41); emitter_.emit_byte(0x53);  // push rbx
        emitter_.emit_byte(0x41); emitter_.emit_byte(0x54);  // push r12
        emitter_.emit_byte(0x41); emitter_.emit_byte(0x55);  // push r13
        emitter_.emit_byte(0x41); emitter_.emit_byte(0x56);  // push r14
        emitter_.emit_byte(0x41); emitter_.emit_byte(0x57);  // push r15
        
        // Push arguments onto stack in reverse order
        int stack_args = 0;
        for (int i = static_cast<int>(call->arguments.size()) - 1; i >= 0; i--) {
            compile_expr(call->arguments[i].get());
            emitter_.emit_byte(0x50);  // push rax
            stack_args++;
        }
        
        // Call function (relative offset will be patched later)
        emitter_.emit_byte(0xe8);  // call rel32
        emitter_.emit_i32(0);  // placeholder offset - will be patched
        size_t call_pos = emitter_.offset() - 4;
        
        // Record for backpatching with target function name
        jump_fixups_.push_back({call_pos, call->callee.lexeme, false});
        
        // Restore stack: arguments only
        emitter_.emit_byte(0x48);
        emitter_.emit_byte(0x83);
        emitter_.emit_byte(0xc4);
        emitter_.emit_byte(static_cast<uint8_t>(stack_args * 8));  // add rsp, stack_args*8
        
        // Restore callee-saved registers
        emitter_.emit_byte(0x41); emitter_.emit_byte(0x5f);  // pop r15
        emitter_.emit_byte(0x41); emitter_.emit_byte(0x5e);  // pop r14
        emitter_.emit_byte(0x41); emitter_.emit_byte(0x5d);  // pop r13
        emitter_.emit_byte(0x41); emitter_.emit_byte(0x5c);  // pop r12
        emitter_.emit_byte(0x5b);  // pop rbx
    } else if (auto* grp = dynamic_cast<const GroupingExpr*>(expr)) {
        compile_expr(grp->expression.get());
    } else {
        emit_mov_rax_imm64(0);
    }
}

void CodeGen::compile_stmt(const Stmt* stmt) {
    if (auto* vd = dynamic_cast<const VarDeclStmt*>(stmt)) {
        int32_t offset = alloc_stack_var(vd->name.lexeme);
        if (vd->initializer) {
            compile_expr(vd->initializer.get());
            emit_mov_stack_rax(offset);
        }
    } else if (auto* ps = dynamic_cast<const PrintStmt*>(stmt)) {
        compile_expr(ps->value.get());
        emit_print_integer();
    } else if (auto* es = dynamic_cast<const ExpressionStmt*>(stmt)) {
        if (es->expression) {
            compile_expr(es->expression.get());
        }
    } else if (auto* rs = dynamic_cast<const ReturnStmt*>(stmt)) {
        if (rs->value) {
            compile_expr(rs->value.get());
            emit_epilogue();
            emit_exit_from_rax();
        } else {
            emit_exit_from_rax();
        }
    } else if (auto* iff = dynamic_cast<const IfStmt*>(stmt)) {
        compile_expr(iff->condition.get());
        emit_cmp_rax_rbx();  // cmp rax, 0 (rbx should be 0)
        // Actually we need to compare rax with 0
        // mov rbx, 0; cmp rax, rbx
        emit_mov_rax_imm64(0);
        emit_mov_rbx_rax();
        emit_cmp_rax_rbx();
        
        // je end_if (rel32 placeholder)
        size_t je_patch_pos = emitter_.offset();
        emit_je_rel32(0);  // placeholder
        
        compile_stmt(iff->then_branch.get());
        
        // Patch je: target = current position
        int32_t rel = static_cast<int32_t>(emitter_.offset()) - static_cast<int32_t>(je_patch_pos + 4);
        auto& buf = const_cast<std::vector<uint8_t>&>(emitter_.buffer());
        buf[je_patch_pos] = static_cast<uint8_t>(rel & 0xFF);
        buf[je_patch_pos + 1] = static_cast<uint8_t>((rel >> 8) & 0xFF);
        buf[je_patch_pos + 2] = static_cast<uint8_t>((rel >> 16) & 0xFF);
        buf[je_patch_pos + 3] = static_cast<uint8_t>((rel >> 24) & 0xFF);
        
        if (iff->else_branch) {
            compile_stmt(iff->else_branch->get());
        }
    } else if (auto* wh = dynamic_cast<const WhileStmt*>(stmt)) {
        size_t loop_start = emitter_.offset();
        compile_expr(wh->condition.get());
        emit_cmp_rax_rbx();
        emit_mov_rax_imm64(0);
        emit_mov_rbx_rax();
        emit_cmp_rax_rbx();
        
        // je loop_end (rel32 placeholder)
        size_t je_patch_pos = emitter_.offset();
        emit_je_rel32(0);
        
        compile_stmt(wh->body.get());
        
        // jmp loop_start (rel32)
        size_t jmp_patch_pos = emitter_.offset();
        emit_jmp_rel32(0);
        
        // Patch je: target = current position (after loop body)
        int32_t rel_je = static_cast<int32_t>(emitter_.offset()) - static_cast<int32_t>(je_patch_pos + 4);
        auto& buf = const_cast<std::vector<uint8_t>&>(emitter_.buffer());
        buf[je_patch_pos] = static_cast<uint8_t>(rel_je & 0xFF);
        buf[je_patch_pos + 1] = static_cast<uint8_t>((rel_je >> 8) & 0xFF);
        buf[je_patch_pos + 2] = static_cast<uint8_t>((rel_je >> 16) & 0xFF);
        buf[je_patch_pos + 3] = static_cast<uint8_t>((rel_je >> 24) & 0xFF);
        
        // Patch jmp: target = loop_start
        int32_t rel_jmp = static_cast<int32_t>(loop_start) - static_cast<int32_t>(jmp_patch_pos + 4);
        buf[jmp_patch_pos] = static_cast<uint8_t>(rel_jmp & 0xFF);
        buf[jmp_patch_pos + 1] = static_cast<uint8_t>((rel_jmp >> 8) & 0xFF);
        buf[jmp_patch_pos + 2] = static_cast<uint8_t>((rel_jmp >> 16) & 0xFF);
        buf[jmp_patch_pos + 3] = static_cast<uint8_t>((rel_jmp >> 24) & 0xFF);
    } else if (auto* bs = dynamic_cast<const BlockStmt*>(stmt)) {
        compile_block(bs->statements);
    }
}

void CodeGen::compile_block(const std::vector<StmtPtr>& statements) {
    for (auto& stmt : statements) {
        compile_stmt(stmt.get());
    }
}

void CodeGen::compile_function(const FunctionStmt* fn) {
    // Record function offset
    function_offsets_[fn->name.lexeme] = emitter_.offset();
    
    emit_prologue();
    
    // Compile function body
    compile_block(fn->body);
    
    // If no explicit return, add exit(0)
    emit_epilogue();
    emit_exit(0);
}

void CodeGen::generate(const std::vector<StmtPtr>& statements, const std::string& output_file) {
    // Compile ALL functions (not just main) so function_offsets_ is populated
    const FunctionStmt* main_fn = nullptr;
    for (auto& stmt : statements) {
        if (auto* fn = dynamic_cast<const FunctionStmt*>(stmt.get())) {
            compile_function(fn.get());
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
    
    // Patch all E8 call instructions - each call needs to know its target
    // We'll use the jump_fixups_ recorded during compilation
    for (const auto& fixup : jump_fixups_) {
        size_t i = fixup.patch_pos;
        if (i + 4 >= buf.size()) continue;
        if (buf[i] != 0xe8) continue;  // call rel32
        
        uint64_t target_offset = 0;
        if (!fixup.target_fn.empty()) {
            auto it = function_offsets_.find(fixup.target_fn);
            if (it != function_offsets_.end()) {
                target_offset = it->second;
            }
        } else {
            // Fallback: first non-main function
            for (auto& stmt : statements) {
                if (auto* fn = dynamic_cast<const FunctionStmt*>(stmt.get())) {
                    if (fn->name.lexeme != "main") {
                        target_offset = function_offsets_[fn->name.lexeme];
                        break;
                    }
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
