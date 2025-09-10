#include <stdbool.h>
#include "cache.h"
#include "riscv.h"
#include "types.h"
#include "utils.h"
#include "pipeline.h"
#include "stage_helpers.h"

uint64_t total_cycle_counter = 0;
uint64_t miss_count = 0;
uint64_t hit_count = 0;
uint64_t stall_counter = 0;
uint64_t branch_counter = 0;
uint64_t fwd_exex_counter = 0;
uint64_t fwd_exmem_counter = 0;

simulator_config_t sim_config = {0};

uint64_t mem_access_counter = 0;

///////////////////////////////////////////////////////////////////////////////

void bootstrap(pipeline_wires_t* pwires_p, pipeline_regs_t* pregs_p, regfile_t* regfile_p)
{
  // PC src must get the same value as the default PC value
  pwires_p->pc_src0 = regfile_p->PC;
}

///////////////////////////
/// STAGE FUNCTIONALITY ///
///////////////////////////

/**
 * STAGE  : stage_fetch
 * output : ifid_reg_t
 **/ 
ifid_reg_t stage_fetch(pipeline_wires_t* pwires_p, regfile_t* regfile_p, Byte* memory_p)
{
  ifid_reg_t ifid_reg = {0};
  /**
   * YOUR CODE HERE
   */
  uint32_t pc = 0;
  uint32_t instruction_bits = 0;
  // mux deciding pc value
  if(pwires_p->pcsrc){
    pc = pwires_p->pc_src1;
  }
  else{
    pc = pwires_p->pc_src0;
  }
  instruction_bits = *(uint32_t *)(memory_p + pc); // load instruction

  ifid_reg.PC = pc;
  ifid_reg.instr.bits = instruction_bits;
  ifid_reg.instr_addr = pc;

  // update for next cycle
  pwires_p->pc_src0 = pc + 4;
  regfile_p->PC = pc + 4;

  // reset since branch is 1-cycle event
  pwires_p->pcsrc = 0;



  #ifdef DEBUG_CYCLE
  printf("[IF ]: Instruction [%08x]@[%08x]: ", instruction_bits, pc);
  decode_instruction(instruction_bits);
  #endif
  return ifid_reg;
}

/**
 * STAGE  : stage_decode
 * output : idex_reg_t
 **/ 
idex_reg_t stage_decode(ifid_reg_t ifid_reg, pipeline_wires_t* pwires_p, regfile_t* regfile_p)
{
  idex_reg_t idex_reg = {0};
  /**
   * YOUR CODE HERE
   */
  uint32_t instruction_bits = ifid_reg.instr.bits;
  Instruction instruction;

  // decode instruction
  instruction.opcode = instruction_bits & ((1U << 7) - 1);

  // Shift right to move to pointer to interpret next fields in instruction.
  instruction_bits >>= 7;

  switch (instruction.opcode) {
  // R-Type
  case 0x33:
    instruction.rtype.rd = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.rtype.funct3 = instruction_bits & ((1U << 3) - 1);
    instruction_bits >>= 3;

    instruction.rtype.rs1 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.rtype.rs2 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.rtype.funct7 = instruction_bits & ((1U << 7) - 1);
    break;

  // I-Type (Load)
  case 0x3:
    instruction.itype.rd = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.itype.funct3 = instruction_bits & ((1U << 3) - 1);
    instruction_bits >>= 3;

    instruction.itype.rs1 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.itype.imm = instruction_bits & ((1U << 12) - 1);
    instruction_bits >>= 12;
    break;

  // SB-Type
  case 0x63:
    instruction.sbtype.imm5 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.sbtype.funct3 = instruction_bits & ((1U << 3) - 1);
    instruction_bits >>= 3;

    instruction.sbtype.rs1 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.sbtype.rs2 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.sbtype.imm7 = instruction_bits & ((1U << 7) - 1);
    instruction_bits >>= 7;
    break;

  // UJ-Type
  case 0x6f:
    instruction.ujtype.rd = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.ujtype.imm = instruction_bits & ((1U << 20) - 1);
    instruction_bits >>= 20;
    break;
  case 0x23:  // s-type (same as r-type, except with funct7 -> imm[11:5], and rd -> imm[4:0])
    instruction.stype.imm5 = instruction_bits & ((1U << 5) - 1);  // extract first 5 bits
    instruction_bits >>= 5; // shift to move onto next bits

    instruction.stype.funct3 = instruction_bits & ((1U << 3) - 1); // extract next 3 bits
    instruction_bits >>= 3;

    instruction.stype.rs1 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.stype.rs2 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.stype.imm7 = instruction_bits & ((1U << 7) - 1);
    break;

  case 0x13:  // i-type (ALU operations) - add, subtraction, etc.
    instruction.itype.rd = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.itype.funct3 = instruction_bits & ((1U << 3) - 1);
    instruction_bits >>= 3;

    instruction.itype.rs1 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.itype.imm = instruction_bits & ((1U << 12) - 1);
    break;
  
  case 0x73:  // i-type (system instructions)
    instruction.itype.rd = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.itype.funct3 = instruction_bits & ((1U << 3) - 1);
    instruction_bits >>= 3;

    instruction.itype.rs1 = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.itype.imm = instruction_bits & ((1U << 12) - 1);
    break;

  case 0x37:  // u-type
    instruction.utype.rd = instruction_bits & ((1U << 5) - 1);
    instruction_bits >>= 5;

    instruction.utype.imm = instruction_bits & ((1U << 20) - 1);
    break;
  }

  if (pwires_p->control_mux_zero) {  // check if bubble needs to be added
		idex_reg.alu_op = 0;
		idex_reg.alu_src = 0;
  	idex_reg.mem_read = false;
  	idex_reg.mem_write = false;
  	idex_reg.reg_write = false;
		idex_reg.mem_to_reg = false;
  	idex_reg.branch = false;	
  }
  else{
    idex_reg = gen_control(ifid_reg.instr); // get control bits
    idex_reg.PC = ifid_reg.PC;
  }
  idex_reg.instr = instruction;
  switch(instruction.opcode) { // place appropriate values in the idex_reg
        case 0x33: // R-type
            idex_reg.imm_val = gen_imm(instruction); // imm value
            idex_reg.rs1 = idex_reg.instr.rtype.rs1; // rs1
            idex_reg.rs2 = idex_reg.instr.rtype.rs2; // rs2
            idex_reg.rd = idex_reg.instr.rtype.rd; // rd
            idex_reg.rs1_val = (sWord)regfile_p->R[instruction.rtype.rs1]; // value in rs1
            idex_reg.rs2_val = (sWord)regfile_p->R[instruction.rtype.rs2]; // value in rs2
            idex_reg.funct3_val = idex_reg.instr.rtype.funct3; // funct3 for future operations
            break;
        case 0x13: // I-type except load
            idex_reg.imm_val = gen_imm(instruction);
            idex_reg.rs1 = instruction.itype.rs1;
            idex_reg.rd = instruction.itype.rd;
            idex_reg.rs1_val = (sWord)regfile_p->R[instruction.itype.rs1];
            idex_reg.rs2_val = 0; //I-type has no rs2
            idex_reg.funct3_val = instruction.itype.funct3;
            break;
        case 0x73: // ecall
            break;
        case 0x63: // SB-type
            idex_reg.imm_val = gen_imm(instruction);
            idex_reg.rd = 0;
            idex_reg.rs1 = instruction.sbtype.rs1;
            idex_reg.rs2 = instruction.sbtype.rs2;
            idex_reg.rs1_val = (sWord)regfile_p->R[instruction.sbtype.rs1];
            idex_reg.rs2_val = (sWord)regfile_p->R[instruction.sbtype.rs2];
            idex_reg.funct3_val = instruction.sbtype.funct3;
            break;
        case 0x6F: // UJ-type
            idex_reg.imm_val = gen_imm(instruction);
            idex_reg.rd = instruction.ujtype.rd;
            idex_reg.rs1_val = 0;
            idex_reg.rs2_val = 0;
            idex_reg.funct3_val = 0;
            break;
        case 0x23: // S-type
            idex_reg.imm_val = gen_imm(instruction);
            idex_reg.rd = 0;
            idex_reg.rs1 = instruction.stype.rs1;
            idex_reg.rs2 = instruction.stype.rs2;
            idex_reg.rs1_val = (sWord)regfile_p->R[instruction.stype.rs1];
            idex_reg.rs2_val = (sWord)regfile_p->R[instruction.stype.rs2];
            idex_reg.funct3_val = instruction.stype.funct3;
            break;
        case 0x03: // I-type load
            idex_reg.imm_val = gen_imm(instruction);
            idex_reg.rs1 = instruction.itype.rs1;
            idex_reg.rd = instruction.itype.rd;
            idex_reg.rs1_val = (sWord)regfile_p->R[instruction.itype.rs1];
            idex_reg.rs2_val = 0;
            idex_reg.funct3_val = instruction.itype.funct3;
            break;
        case 0x37: // U-type
            idex_reg.imm_val = gen_imm(instruction);
            idex_reg.rd = instruction.utype.rd;
            idex_reg.rs1_val = 0;
            idex_reg.rs2_val = 0;
            idex_reg.funct3_val = 0;
            break;
  }

  // pass on values through pipeline
  idex_reg.instr = instruction;
  idex_reg.instr_addr = ifid_reg.instr_addr;
  pwires_p->idex_rs1_value = idex_reg.rs1_val;
  pwires_p->idex_rs2_value = idex_reg.rs2_val;
  pwires_p->idex_imm_value = idex_reg.imm_val;
  pwires_p->mem_to_reg = idex_reg.mem_to_reg;

  #ifdef DEBUG_CYCLE
  printf("[ID ]: Instruction [%08x]@[%08x]: ", ifid_reg.instr.bits, ifid_reg.instr_addr);
  decode_instruction(ifid_reg.instr.bits);
  #endif
  return idex_reg;
}

/**
 * STAGE  : stage_execute
 * output : exmem_reg_t
 **/ 
exmem_reg_t stage_execute(idex_reg_t idex_reg, pipeline_wires_t* pwires_p)
{
  exmem_reg_t exmem_reg = {0};
  /**
   * YOUR CODE HERE
   */
  // initialize variables
  uint32_t result;
  uint32_t control_signal;

  control_signal = gen_alu_control(idex_reg); // get control signal
  
  // pass on pipeline values
  exmem_reg.instr_addr = idex_reg.instr_addr;
  exmem_reg.instr = idex_reg.instr;

  exmem_reg.rd = idex_reg.rd;
  exmem_reg.rs1_val = idex_reg.rs1_val;
  exmem_reg.rs2_val = idex_reg.rs2_val;
  exmem_reg.rs1 = idex_reg.rs1;
  exmem_reg.rs2 = idex_reg.rs2;

  exmem_reg.reg_write = idex_reg.reg_write;
  exmem_reg.mem_read = idex_reg.mem_read;
  exmem_reg.mem_write = idex_reg.mem_write;

  // forward, note that if forward A/B == 0, then no forwarding so no need for its if/else statement
  if (pwires_p->ForwardA == 0x10) {// take alu result form pervious instruction, place into rs1
      exmem_reg.rs1_val = pwires_p->exmem_alu_result;
  } 
  else if (pwires_p->ForwardA == 0x1) {
	  if (pwires_p->mem_to_reg) {  // instruction was load, so take from data memory
      exmem_reg.rs1_val = pwires_p->memwb_read_data; 
	  }
	  else {
		  exmem_reg.rs1_val = pwires_p->memwb_alu_result; // take alu result from 2 instructions ago, place into rs1
	  }
  }

  if (pwires_p->ForwardB == 0x10) {// same logic as before, but rs2 is changed
    exmem_reg.rs2_val = pwires_p->exmem_alu_result;
  }
  else if (pwires_p->ForwardB == 0x1) {
    if (pwires_p->mem_to_reg) { // instruction was load, so take from data memory
      exmem_reg.rs2_val = pwires_p->memwb_read_data; 
    }
	  else {
		  exmem_reg.rs2_val = pwires_p->memwb_alu_result;
	  }
  }

  switch(idex_reg.instr.opcode){ // determine the alu result based on opcode
    case 0x33: // r type
      result = execute_alu(exmem_reg.rs1_val, exmem_reg.rs2_val, control_signal);
      break;

    case 0x63: // branch
      result = 0;
      idex_reg.PC += idex_reg.imm_val;
      break;

    case 0x37: // LUI
      result = idex_reg.imm_val << 12;
      break;

    case 0x6F: //JAL
      result = idex_reg.PC + 4;
      idex_reg.PC += (idex_reg.imm_val);
      break;

    default: // main alu
      result = execute_alu(exmem_reg.rs1_val, sign_extend_number(idex_reg.imm_val, 12), control_signal);
      break;
    }
  
  if(idex_reg.instr.opcode == 0x23){ // stype
    switch(idex_reg.instr.stype.funct3){ // byte
      case 0x0:
        exmem_reg.rs2_val = sign_extend_number(exmem_reg.rs2_val & 0xFF, 8);
        break;
      
      case 0x1: // halfword
        exmem_reg.rs2_val = sign_extend_number(exmem_reg.rs2_val & 0xFFFF, 16);
        break;
      
      case 0x2:
        exmem_reg.rs2_val = exmem_reg.rs2_val & 0xFFFFFFFF;
        break;

      default:
        exmem_reg.rs2_val = -2;
        break;
    }
  }
  // passthrough wires
  exmem_reg.PC = idex_reg.PC;
  exmem_reg.mem_read = idex_reg.mem_read;
  exmem_reg.mem_write = idex_reg.mem_write;
  exmem_reg.reg_write = idex_reg.reg_write;
  exmem_reg.mem_to_reg = idex_reg.mem_to_reg;

  exmem_reg.alu_result = result;

  exmem_reg.alu_control = control_signal;
  exmem_reg.instr_bits = idex_reg.instr.bits; 
  pwires_p->exmem_alu_result = exmem_reg.alu_result;


  #ifdef DEBUG_CYCLE
  printf("[EX ]: Instruction [%08x]@[%08x]: ", idex_reg.instr.bits, idex_reg.instr_addr);
  decode_instruction(idex_reg.instr.bits);
  #endif

  return exmem_reg;
}

/**
 * STAGE  : stage_mem
 * output : memwb_reg_t
 **/ 
memwb_reg_t stage_mem(exmem_reg_t exmem_reg, pipeline_wires_t* pwires_p, Byte* memory_p, Cache* cache_p)
{
  memwb_reg_t memwb_reg = {0};
  /**
   * YOUR CODE HERE
   */
  memwb_reg.instr_bits = exmem_reg.instr_bits;
  
  // pass through to memwb
  memwb_reg.mem_to_reg = exmem_reg.mem_to_reg;
  memwb_reg.reg_write = exmem_reg.reg_write;

  memwb_reg.instr = exmem_reg.instr;
  memwb_reg.instr_addr = exmem_reg.instr_addr;
  memwb_reg.alu_result = exmem_reg.alu_result;
  memwb_reg.rd = exmem_reg.rd;
  memwb_reg.rs1 = exmem_reg.rs1;
  memwb_reg.rs2 = exmem_reg.rs2;
  memwb_reg.read_data = exmem_reg.alu_result;

  pwires_p->memwb_alu_result = exmem_reg.alu_result;

  pwires_p->pcsrc = gen_branch(exmem_reg, pwires_p);  // check if branch condition is satisifed, if true, then update with branch offset
  
  pwires_p->pc_src1 = exmem_reg.PC;
  

  if(exmem_reg.mem_write){  // if writing to memory...
    switch(exmem_reg.instr.stype.funct3){
      case 0x0: // sb, only lowest byte (8 bits)
        memory_p[exmem_reg.alu_result] = exmem_reg.rs2_val;  // the alu result goes into data memory block's address
        break;
      case 0x1: // sh, half word is 2 bytes, so store lowest 2 bytes (16 bits)
        memory_p[exmem_reg.alu_result] = exmem_reg.rs2_val;
        memory_p[exmem_reg.alu_result + 1] = exmem_reg.rs2_val >> 8;  // 2nd byte
        break;
      case 0x2: // sw, word is 4 bytes, so store lowest 4 bytes (32 bits)
        memory_p[exmem_reg.alu_result] = exmem_reg.rs2_val;
        memory_p[exmem_reg.alu_result + 1] = exmem_reg.rs2_val >> 8;
        memory_p[exmem_reg.alu_result + 2] = exmem_reg.rs2_val >> 16;  // 3rd byte
        memory_p[exmem_reg.alu_result + 3] = exmem_reg.rs2_val >> 24;  // 4th byte
        break;
      default:  // if not any of these, then don't write anything
        memory_p[exmem_reg.alu_result] = 0;
        break;
    }
  }

  if(exmem_reg.mem_read){  // if reading from memory
    uint32_t read_data = 0;
    switch(exmem_reg.instr.itype.funct3){  // load operation
      case 0x0:  // lb, load lowest byte (8 bits)
        read_data |= memory_p[exmem_reg.alu_result];
        read_data |= sign_extend_number(read_data, 8);  // bitwise pack the last byte (8 bits)
        break;
      case 0x1: // lh, half word is 2 bytes (16 bits), so load lowest 2 bytes
        read_data |= memory_p[exmem_reg.alu_result];
        read_data |= memory_p[exmem_reg.alu_result + 1] << 8; // 2nd byte by shifting back left 8 bits
        read_data |= sign_extend_number(read_data, 16);
        break;
      case 0x2: // lw, word is 4 bytes (32 bits), so load lowest 4 bytes
        read_data |= memory_p[exmem_reg.alu_result];
        read_data |= memory_p[exmem_reg.alu_result + 1] << 8;
        read_data |= memory_p[exmem_reg.alu_result + 2] << 16; // 3rd byte
        read_data |= memory_p[exmem_reg.alu_result + 3] << 24; // 4th byte
        read_data |= sign_extend_number(read_data, 32);
        break;
    }
    memwb_reg.read_data = read_data;
    memwb_reg.instr_bits = exmem_reg.instr_bits;
    pwires_p->memwb_read_data = read_data;
  }

  #ifdef DEBUG_CYCLE
  printf("[MEM]: Instruction [%08x]@[%08x]: ", exmem_reg.instr_bits, exmem_reg.instr_addr);
  decode_instruction(exmem_reg.instr_bits);
  #endif

  return memwb_reg;
}

/**
 * STAGE  : stage_writeback
 * output : nothing - The state of the register file may be changed
 **/ 
void stage_writeback(memwb_reg_t memwb_reg, pipeline_wires_t* pwires_p, regfile_t* regfile_p)
{
  /**
   * YOUR CODE HERE
   */
  if(memwb_reg.reg_write && (memwb_reg.instr.bits != 0)) { // if writing to register
    if(memwb_reg.rd != 0){
      if(memwb_reg.mem_to_reg){ // if taking value from memory and storing in register
        regfile_p->R[memwb_reg.rd] = memwb_reg.read_data;
      }

      else{ // take alu result and store into register
        regfile_p->R[memwb_reg.rd] = memwb_reg.alu_result;
      }
    }
  }

  #ifdef DEBUG_CYCLE
  printf("[WB ]: Instruction [%08x]@[%08x]: ", memwb_reg.instr_bits, memwb_reg.instr_addr);
  decode_instruction(memwb_reg.instr_bits);
  #endif
}


///////////////////////////////////////////////////////////////////////////////

/** 
 * excite the pipeline with one clock cycle
 **/
void cycle_pipeline(regfile_t* regfile_p, Byte* memory_p, Cache* cache_p, pipeline_regs_t* pregs_p, pipeline_wires_t* pwires_p, bool* ecall_exit)
{
  #ifdef DEBUG_CYCLE
  printf("v==============");
  printf("Cycle Counter = %5ld", total_cycle_counter);
  printf("==============v\n\n");
  #endif

  // process each stage

  /* Output               |    Stage      |       Inputs  */
  pregs_p->ifid_preg.inp  = stage_fetch     (pwires_p, regfile_p, memory_p);
  detect_hazard(pregs_p, pwires_p, regfile_p);
  pregs_p->idex_preg.inp  = stage_decode    (pregs_p->ifid_preg.out, pwires_p, regfile_p);
  gen_forward(pregs_p, pwires_p);
  pregs_p->exmem_preg.inp = stage_execute   (pregs_p->idex_preg.out, pwires_p);

  pregs_p->memwb_preg.inp = stage_mem       (pregs_p->exmem_preg.out, pwires_p, memory_p, cache_p);

                            stage_writeback (pregs_p->memwb_preg.out, pwires_p, regfile_p);

  if (pwires_p->pcsrc) {
      branch_counter++;

      uint32_t flushed_if_pc = pregs_p->ifid_preg.inp.instr_addr; // save before being flushed

      // Flush IF/ID
      pregs_p->ifid_preg.inp = (ifid_reg_t){0};
      pregs_p->ifid_preg.inp.instr.bits = 0x00000013;
      pregs_p->ifid_preg.inp.instr_addr = flushed_if_pc;

      // Flush ID/EX and insert NOP
      pregs_p->idex_preg.inp = (idex_reg_t){0};
      pregs_p->idex_preg.inp.instr.bits = 0x00000013;
      pregs_p->idex_preg.inp.instr_addr = pregs_p->ifid_preg.out.instr_addr;
      pregs_p->idex_preg.inp.alu_op = 0;
      pregs_p->idex_preg.inp.alu_src = 0;
      pregs_p->idex_preg.inp.mem_read = false;
      pregs_p->idex_preg.inp.mem_write = false;
      pregs_p->idex_preg.inp.reg_write = false;
      pregs_p->idex_preg.inp.mem_to_reg = false;
      pregs_p->idex_preg.inp.branch = false;

      // Flush EX/MEM and insert NOP
      pregs_p->exmem_preg.inp = (exmem_reg_t){0};
      pregs_p->exmem_preg.inp.instr.bits = 0x00000013;
      pregs_p->exmem_preg.inp.instr_bits = 0x00000013;
      pregs_p->exmem_preg.inp.instr_addr = pregs_p->idex_preg.out.instr_addr;
      pregs_p->exmem_preg.inp.alu_result = 0;
      pregs_p->exmem_preg.inp.reg_write = false;
      pregs_p->exmem_preg.inp.mem_read = false;
      pregs_p->exmem_preg.inp.mem_write = false;
      pregs_p->exmem_preg.inp.mem_to_reg = false;

      #ifdef DEBUG_CYCLE
      printf("[CPL]: Pipeline Flushed\n");
      #endif
    }
  // update all the output registers for the next cycle from the input registers in the current cycle
  pregs_p->ifid_preg.out  = pregs_p->ifid_preg.inp;
  pregs_p->idex_preg.out  = pregs_p->idex_preg.inp;
  pregs_p->exmem_preg.out = pregs_p->exmem_preg.inp;
  pregs_p->memwb_preg.out = pregs_p->memwb_preg.inp;

  /////////////////// NO CHANGES BELOW THIS ARE REQUIRED //////////////////////

  // increment the cycle
  total_cycle_counter++;

  #ifdef DEBUG_REG_TRACE
  print_register_trace(regfile_p);
  #endif

  /**
   * check ecall condition
   * To do this, the value stored in R[10] (a0 or x10) should be 10.
   * Hence, the ecall condition is checked by the existence of following
   * two instructions in sequence:
   * 1. <instr>  x10, <val1>, <val2> 
   * 2. ecall
   * 
   * The first instruction must write the value 10 to x10.
   * The second instruction is the ecall (opcode: 0x73)
   * 
   * The condition checks whether the R[10] value is 10 when the
   * `memwb_reg.instr.opcode` == 0x73 (to propagate the ecall)
   * 
   * If more functionality on ecall needs to be added, it can be done
   * by adding more conditions on the value of R[10]
   */
  if( (pregs_p->memwb_preg.out.instr.bits == 0x00000073) &&
      (regfile_p->R[10] == 10) )
  {
    *(ecall_exit) = true;
  }
}
