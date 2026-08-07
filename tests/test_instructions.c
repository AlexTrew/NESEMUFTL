#include "../instructions.c"
#include <check.h>
#include <stdint.h>
#include "../cpu.c"

uint8_t bus[0xFFFF];
CpuState* cpu;

void setup(void) {
  for(uint16_t i=0;i<sizeof(bus)/sizeof(bus[0]);i++){
    bus[i] = 0x00;
  }
  cpu = init_cpu(bus);
}

void teardown(void) {
  delete_cpu(cpu);
}


START_TEST(test_mem_addresses_on_same_page_check) {
  // Arrange
  uint16_t a = 0x00FD;
  uint16_t b = 0x00ED;

  // Act
  bool res = mem_addresses_on_same_page(a, b);

  // Assert
  ck_assert(res == false);

  // Arrange
  a = 0x00E2;
  b = 0x00E5;

  // Act
  res = mem_addresses_on_same_page(a, b);

  // Assert
  ck_assert(res == true);
}
END_TEST

START_TEST(test_absolute_adc_instruction) {
  // Arrange
  // Operand_Address location
  bus[0x00FE] = 0xDD;
  bus[0x00FF] = 0xDD;

  // Operand address and register values
  bus[0xDDDD] = 0x01;
  cpu->pc = 0x00FD;
  cpu->a = 0x01;

  // Act
  ADC_(cpu, ABS);

  // Assert
  ck_assert_msg(cpu->a == 0x02, "result %#04x != expected %#04x", cpu->a, 0x01);
}
END_TEST

START_TEST(test_absolute_adc_instruction_with_overflow) {
  // Arrange
  // Operand_Address location
  bus[0x00FE] = 0xDD;
  bus[0x00FF] = 0xDD;

  // Operand_Address value
  bus[0xDDDD] = 4;
  
  cpu->pc = 0x00FD;
  cpu->a = 128;

  // Act (-128 + -1 should equal 127 and set the V flag to true)
  ADC_(cpu, ABS);


  // Assert
  ck_assert_msg((int8_t)cpu->a == -124 , "result %#04x != expected %#04x", (int8_t)cpu->a, -124);

  ck_assert_msg(get_status_flag(cpu, V), "expected V to be true, but it is false");

}
END_TEST

START_TEST(test_absolute_sbc_instruction_with_carry) {
  // Arrange
  // Operand_Address location
  bus[0x00FE] = 0xDD;
  bus[0x00FF] = 0xDD;

  set_status_flag(cpu, C, 1);

  // Operand address and register values
  bus[0xDDDD] = 0x01;
  cpu->pc = 0x00FD;
  cpu->a = 0x04;

  // Act
  SBC_(cpu, ABS);

  // Assert
  uint8_t expected = 0x03;
  ck_assert_msg(cpu->a == expected, "result %#04x != expected %#04x", cpu->a, expected);
}
END_TEST

START_TEST(test_absolute_sbc_instruction_no_carry) {
  // Arrange
  // Operand_Address location
  bus[0x00FE] = 0xDD;
  bus[0x00FF] = 0xDD;


  // Operand address and register values
  bus[0xDDDD] = 0x01;
  cpu->pc = 0x00FD;
  cpu->a = 0x04;

  // Act
  SBC_(cpu, ABS);

  // Assert
  uint8_t expected = 0x02;
  ck_assert_msg(cpu->a == expected, "result %#04x != expected %#04x", cpu->a, expected);
}
END_TEST


START_TEST(test_immediate_and_instruction) {
  // Arrange
  // Operand_Address location
  bus[0x00FE] = 0x01;

  // Accumulator
  cpu->a = 0x11;
  
  cpu->pc = 0x00FD;


  // Act
  AND_(cpu, IMM);

  // Assert
  uint8_t expected = 0x01;
  ck_assert_msg(cpu->a == expected, "result %#04x != expected %#04x", cpu->a, expected);
}
END_TEST

START_TEST(test_bcc_instruction_same_page) {
  // Arrange
  set_status_flag(cpu, C, false);

  bus[0x00E1] = 0x00E5;
  cpu->pc = 0x00E0;

  // Act
  CpuInstructionResult res = BCC_(cpu, RELATIVE);

  // Assert
  uint8_t expected_additional_cpu_cycles = 1;

  int8_t expected_pc_offset = 3;

  ck_assert_msg(res.pc_offset==expected_pc_offset, "result %#04x != expected %#04x", cpu->pc, expected_pc_offset);
  ck_assert_msg(res.additional_cpu_cycles == expected_additional_cpu_cycles, "got %d additional cycles != expected %d", res.additional_cpu_cycles, expected_additional_cpu_cycles);
}
END_TEST

START_TEST(test_bcc_instruction_different_page) {
  // Arrange
  set_status_flag(cpu, C, false);

  bus[0x00DD] = 0x00E4;
  cpu->pc = 0x00DC;

  // Act
  CpuInstructionResult res = BCC_(cpu, RELATIVE);

  // Assert
  uint8_t expected_additional_cpu_cycles = 2;

  int8_t expected_pc_offset = 6;

  ck_assert_msg(res.pc_offset==expected_pc_offset, "result %#04x != expected %#04x", res.pc_offset, expected_pc_offset);
  ck_assert_msg(res.additional_cpu_cycles == expected_additional_cpu_cycles, "got %d additional cycles != expected %d", res.additional_cpu_cycles, expected_additional_cpu_cycles);
}
END_TEST

START_TEST(test_stack_push) {
  /*
  cpu->stkptr = 0x07;
  uint8_t expected = 52;

  stack_push(cpu, expected);

  uint8_t actual = cpu->bus[0x0107];

  ck_assert_msg(expected == actual, "result %d != expected %d", actual, expected);
  */
}
END_TEST

START_TEST(test_stack_pop) {
  /*
  cpu->stkptr = 0x07;

  uint8_t expected = 52;
  
  cpu->bus[0x0107] = expected;

  uint8_t actual = stack_pop(cpu);

  ck_assert_msg(actual == expected, "result %d != expected %d", actual, expected);
  */
}
END_TEST

START_TEST(test_jump_absolute) {
  // Arrange

  bus[0x00E1] = 0xFE;
  bus[0x00E2] = 0xDC;
  cpu->pc = 0x00E0;
  cpu->x = 1;

  // Act
  JMP_(cpu, ABS);

  // Assert
  uint16_t expected = 0xDCFE;

  ck_assert_msg(cpu->pc == expected, "result %#06x != expected %#06x", cpu->pc, expected);
}
END_TEST


START_TEST(test_jump_indirect) {
  // Arrange

  bus[0x00E1] = 0xA0;
  bus[0x00E2] = 0xDC;
  cpu->pc = 0x00E0;
  cpu->x = 1;

  bus[0xDCA1] = 0xFE;
  bus[0xDCA2] = 0xDC;

  // Act
  JMP_(cpu, INDIRECT);

  // Assert
  uint16_t expected = 0xDCFE;

  ck_assert_msg(cpu->pc == expected, "result %#06x != expected %#06x", cpu->pc, expected);
}
END_TEST

START_TEST(test_ROL_ZP) {
  // Arrange

  uint16_t target_mem_location = 0xD1;

  cpu->pc = 0x00E0;
  bus[0x00E1] = 0xD1;
  bus[0x00D1] = 2; // 0010

  // Act
  ROL_(cpu, ZP);

  // Assert
  uint16_t expected = 4; // 0100

  ck_assert_msg(bus[target_mem_location] == expected, "result %#06x != expected %#06x", bus[target_mem_location], expected);
}
END_TEST

START_TEST(test_ROR_ZP) {
  // Arrange

  uint16_t target_mem_location = 0xD1;

  cpu->pc = 0x00E0;
  bus[0x00E1] = 0xD1;
  bus[0x00D1] = 1; // 0010

  // Act
  ROR_(cpu, ZP);

  // Assert
  uint16_t expected = 0; // 0100

  ck_assert_msg(bus[target_mem_location] == expected, "result %#06x != expected %#06x", bus[target_mem_location], expected);
  ck_assert_msg(get_status_flag(cpu, C) == 1, "result %#06x != expected %#06x", get_status_flag(cpu, C), 1);
  
}
END_TEST


Suite* create_instruction_case(Suite* s){
  TCase* tc = tcase_create("Instruction tests");

  tcase_add_checked_fixture(tc, setup, teardown);
  tcase_add_test(tc, test_stack_push);
  tcase_add_test(tc, test_stack_pop);
  tcase_add_test(tc, test_mem_addresses_on_same_page_check);
  tcase_add_test(tc, test_bcc_instruction_same_page);
  tcase_add_test(tc, test_bcc_instruction_different_page);
  tcase_add_test(tc, test_absolute_adc_instruction);
  tcase_add_test(tc, test_absolute_adc_instruction_with_overflow);
  tcase_add_test(tc, test_absolute_sbc_instruction_with_carry);
  tcase_add_test(tc, test_absolute_sbc_instruction_no_carry);
  tcase_add_test(tc,test_immediate_and_instruction);
  tcase_add_test(tc,test_jump_absolute);
  tcase_add_test(tc, test_jump_indirect);
  tcase_add_test(tc, test_ROL_ZP);
  tcase_add_test(tc, test_ROR_ZP);

  suite_add_tcase(s, tc);

  return s;
}

int main(){
  int failed = 0;

  Suite *s = suite_create("Instruction tests");

  create_instruction_case(s);

  SRunner* sr = srunner_create(s);
  srunner_set_fork_status(sr, CK_NOFORK);
  srunner_set_log(sr, "test_instructions.log");
  srunner_set_xml(sr, "test_instructions.xml");
  srunner_run_all(sr, CK_VERBOSE);

  failed = srunner_ntests_failed(sr);
  srunner_free(sr);
  return (failed == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
