#include <stdio.h> // for stderr
#include <stdlib.h> // for exit()
#include "types.h"
#include "utils.h"
#include "riscv.h"

void execute_rtype(Instruction, Processor *);
void execute_itype_except_load(Instruction, Processor *);
void execute_branch(Instruction, Processor *);
void execute_jal(Instruction, Processor *);
void execute_load(Instruction, Processor *, Byte *);
void execute_store(Instruction, Processor *, Byte *);
void execute_ecall(Processor *, Byte *);
void execute_lui(Instruction, Processor *);

void execute_instruction(uint32_t instruction_bits, Processor *processor,Byte *memory) {    
    Instruction instruction = parse_instruction(instruction_bits);
    switch(instruction.opcode) {
        case 0x33:
            execute_rtype(instruction, processor);
            break;
        case 0x13:
            execute_itype_except_load(instruction, processor);
            break;
        case 0x73:
            execute_ecall(processor, memory);
            break;
        case 0x63:
            execute_branch(instruction, processor);
            break;
        case 0x6F:
            execute_jal(instruction, processor);
            break;
        case 0x23:
            execute_store(instruction, processor, memory);
            break;
        case 0x03:
            execute_load(instruction, processor, memory);
            break;
        case 0x37:
            execute_lui(instruction, processor);
            break;
        default: // undefined opcode
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }
}

void execute_rtype(Instruction instruction, Processor *processor) {
    switch (instruction.rtype.funct3){
        case 0x0:
            switch (instruction.rtype.funct7) {
                case 0x0:
                    // Add
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) +
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                case 0x1:
                    // Mul
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) *
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                case 0x20:
                    // Sub
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) -
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;
        /* YOUR CODE HERE */
	/* deal with other cases */
        case 0x01:
            switch (instruction.rtype.funct7) {
                case 0x00:
                    // sll
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) <<
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                case 0x01:
                    // mulh
                    processor->R[instruction.rtype.rd] =
                        (((sWord)processor->R[instruction.rtype.rs1]) *
                        ((sWord)processor->R[instruction.rtype.rs2])
                        ) >> 16;
                    break;
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;
        case 0x02:
            switch (instruction.rtype.funct7) {
                case 0x00:
                    // slt
                    processor->R[instruction.rtype.rd] =
                        (((sWord)processor->R[instruction.rtype.rs1]) <
                        ((sWord)processor->R[instruction.rtype.rs2])
                        ) ? 1 : 0;
                    break;
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;
        case 0x4:
            switch (instruction.rtype.funct7) {
                case 0x00:
                    // xor
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) ^
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                case 0x01:
                    // div
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) /
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;                   
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;
        case 0x5:
            switch (instruction.rtype.funct7) {
                case 0x00:
                    // srl
                    processor->R[instruction.rtype.rd] =
                        ((Word)processor->R[instruction.rtype.rs1]) >>
                        ((Word)processor->R[instruction.rtype.rs2]);
                    break;
                case 0x20:
                    // sra
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) >>
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;                   
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;
        case 0x6:
            switch (instruction.rtype.funct7) {
                case 0x00:
                    // or
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) |
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;
                case 0x01:
                    // rem
                    processor->R[instruction.rtype.rd] =
                        ((sWord)processor->R[instruction.rtype.rs1]) %
                        ((sWord)processor->R[instruction.rtype.rs2]);
                    break;                   
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;
        case 0x7:
            switch (instruction.rtype.funct7) {
                case 0x00:
                    // and
                    processor->R[instruction.rtype.rd] =
                        ((Word)processor->R[instruction.rtype.rs1]) &
                        ((Word)processor->R[instruction.rtype.rs2]);
                    break;                 
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }

    // update PC
    processor->PC += 4;
}

void execute_itype_except_load(Instruction instruction, Processor *processor) {
int new_imm = sign_extend_number(instruction.itype.imm, 12);
    switch (instruction.itype.funct3) {
        /* YOUR CODE HERE */
        case 0x0:
            // addi
            processor->R[instruction.itype.rd] =
                ((sWord)processor->R[instruction.itype.rs1]) +
                (new_imm);
            break;
        case 0x01:
            switch (instruction.rtype.funct7) {
                case 0x00:
                // slli
                processor->R[instruction.itype.rd] =
                    ((sWord)processor->R[instruction.itype.rs1]) <<
                    (new_imm);
                break;
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;
        case 0x2:
            // slti
            processor->R[instruction.itype.rd] =
                (((sWord)processor->R[instruction.itype.rs1]) <
                (new_imm)
                ) ? 1 : 0;
            break;
        case 0x4:
            // xori
            processor->R[instruction.itype.rd] =
                ((sWord)processor->R[instruction.itype.rs1]) ^
                (new_imm);
            break;
        case 0x5:
            switch (instruction.rtype.funct7) {
                case 0x00:
                    // srli
                    processor->R[instruction.itype.rd] =
                        ((Word)processor->R[instruction.itype.rs1]) >>
                        (new_imm);
                    break;
                case 0x20:
                    // srai                    
                    processor->R[instruction.itype.rd] =
                        ((sWord)processor->R[instruction.itype.rs1]) >>
                        (new_imm);
                    break;                   
                default:
                    handle_invalid_instruction(instruction);
                    exit(-1);
                    break;
            }
            break;
        case 0x6:
            // ori
            processor->R[instruction.itype.rd] =
                ((sWord)processor->R[instruction.itype.rs1]) |
                (new_imm);
            break;
        case 0x7:
            // andi
            processor->R[instruction.itype.rd] =
                ((sWord)processor->R[instruction.itype.rs1]) &
                (new_imm);
            break;   
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }
    // update PC
    processor->PC += 4;
}

void execute_ecall(Processor *p, Byte *memory) {
    Register i;
    
    // syscall number is given by a0 (x10)
    // argument is given by a1
    switch(p->R[10]) {
        case 1: // print an integer
            printf("%d",p->R[11]);
            p->PC += 4;
            break;
        case 4: // print a string
            for(i=p->R[11];i<MEMORY_SPACE && load(memory,i,LENGTH_BYTE);i++) {
                printf("%c",load(memory,i,LENGTH_BYTE));
            }
            p->PC += 4;
            break;
        case 10: // exit
            printf("exiting the simulator\n");
            exit(0);
            break;
        case 11: // print a character
            printf("%c",p->R[11]);
            p->PC += 4;
            break;
        default: // undefined ecall
            printf("Illegal ecall number %d\n", p->R[10]);
            exit(-1);
            break;
    }
}

void execute_branch(Instruction instruction, Processor *processor) {
int new_offset = get_branch_offset(instruction);
    switch (instruction.sbtype.funct3) {
        /* YOUR CODE HERE */
        case 0x0:
            // beq
                if (processor->R[instruction.sbtype.rs1] == processor->R[instruction.sbtype.rs2]) {
                    processor -> PC += new_offset;
                }
                else {
                    processor -> PC += 4;
                }
            break;
        case 0x1:
            // bne
                if (processor->R[instruction.sbtype.rs1] != processor->R[instruction.sbtype.rs2]) {
                    processor -> PC += new_offset;
                }
                else {
                    processor -> PC += 4;
                }
            break;
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }
}

void execute_load(Instruction instruction, Processor *processor, Byte *memory) {
    // To find memory address, add sign-extended imm to rs1
    Address address = processor->R[instruction.itype.rs1] + instruction.itype.imm;
    switch (instruction.itype.funct3) {
        /* YOUR CODE HERE */
        case 0x0:  // lb - loading byte (w/ sign extension)
            processor->R[instruction.itype.rd] = (Word)((sByte)load(memory, address, LENGTH_BYTE));  // cast to signed type before extension to 32 bit
            break;
        case 0x1:  // lh - loading halfword (w/ sign extension)
            processor->R[instruction.itype.rd] = (Word)((sHalf)load(memory, address, LENGTH_HALF_WORD));
            break;
        case 0x2:  // lw - load word
            processor->R[instruction.itype.rd] = load(memory, address, LENGTH_WORD);
            break;
        // skip 0x3 ld, since it loads a doubleword, a 64-bit value, whereas this is a 32-bit word emulator
        case 0x4:  // lbu - load byte unsigned
            processor->R[instruction.itype.rd] = load(memory, address, LENGTH_BYTE);
            break;
        case 0x5:  // lhu - load halfword unsigned
            processor->R[instruction.itype.rd] = load(memory, address, LENGTH_HALF_WORD);
            break;

        default:
            handle_invalid_instruction(instruction);
            break;
    }

    // update PC to next instruction by advancing by 4 bytes (32 bits)
    processor->PC += 4;
}

void execute_store(Instruction instruction, Processor *processor, Byte *memory) {
    // offset is combination of both imm1 and imm2
    sWord offset = get_store_offset(instruction);
    // address is rs1 + offset
    Address address = processor->R[instruction.stype.rs1] + offset;
    // value is rs2
    Word value = processor->R[instruction.stype.rs2];

    switch (instruction.stype.funct3) {
        /* YOUR CODE HERE */
        case 0x0:  // sb - store byte
            store(memory, address, LENGTH_BYTE, value);
            break;
        case 0x1:  // sh - store halfword
            store(memory, address, LENGTH_HALF_WORD, value);
            break;
        case 0x2:  // sw - store word
            store(memory, address, LENGTH_WORD, value);
            break;
        default:
            handle_invalid_instruction(instruction);
            exit(-1);
            break;
    }

    processor->PC += 4;
}

void execute_jal(Instruction instruction, Processor *processor) {
    /* YOUR CODE HERE */
    // since UJ's encoding is different (20|10:1|11|19:12), we need to re-construct it into a 21-bit value
    processor->R[instruction.ujtype.rd] = processor->PC + 4;
    processor->PC += get_jump_offset(instruction);
    processor->R[0] = 0;
}

void execute_lui(Instruction instruction, Processor *processor) {
    /* YOUR CODE HERE */
    processor->R[instruction.utype.rd] = instruction.utype.imm << 12;
    processor->PC += 4;
}

void store(Byte *memory, Address address, Alignment alignment, Word value) {
    /* YOUR CODE HERE */
    if(alignment == LENGTH_BYTE){  // consists of 8 bits (1 byte)
        memory[address] = value & 0xFF;  // stores the lowest significant byte
    }
    else if(alignment == LENGTH_HALF_WORD){  // consists of 16 bits (2 bytes)
        memory[address] = value & 0xFF;
        memory[address + 1] = (value >> 8) & 0xFF;  // shift right to next byte
    }
    else if (alignment == LENGTH_WORD){  // consists of 32 bits (4 bytes)
        memory[address] = value & 0xFF;
        memory[address + 1] = (value >> 8) & 0xFF;
        memory[address + 2] = (value >> 16) & 0xFF;
        memory[address + 3] = (value >> 24) & 0xFF;
    }
    else{  // catchall in case alignment isn't valid
        printf("Invalid alignment: %d\n", alignment);
        exit(-1);
    }

}

Word load(Byte *memory, Address address, Alignment alignment) {
    if(alignment == LENGTH_BYTE) {
        return memory[address];
    } else if(alignment == LENGTH_HALF_WORD) {
        return (memory[address+1] << 8) + memory[address];
    } else if(alignment == LENGTH_WORD) {
        return (memory[address+3] << 24) + (memory[address+2] << 16)
               + (memory[address+1] << 8) + memory[address];
    } else {
        printf("Error: Unrecognized alignment %d\n", alignment);
        exit(-1);
    }
}
