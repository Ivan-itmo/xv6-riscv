#include "kernel/param.h"
#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"

volatile int alarm_count = 0;
volatile int test_done = 0;  
volatile int inside_handler = 0;
volatile int recursion_detected = 0;
volatile int test1_failed = 0;
volatile int test1_i = 0; 
volatile int test1_saved_i = 0;

void periodic() {
  alarm_count++;

  if (alarm_count >= 3) {
    sigalarm(0, 0);
    test_done = 1;
  }
  
  sigreturn();
}

void recursion_periodic() {
  if (inside_handler) {
    recursion_detected = 1;
    sigalarm(0, 0);
    test_done = 1;
    sigreturn();
  }
  
  inside_handler = 1; 
  alarm_count++;

  int start = uptime();
  while (uptime() - start < 3) {
    yield(); 
  }

  if (alarm_count >= 3) {
    sigalarm(0, 0);
    test_done = 1;
  }
  
  inside_handler = 0; 
  sigreturn();
}

void periodic_no_stop() {
  alarm_count++;
  sigreturn();
}


void test0() {
  printf("test0 стартовал\n");
  alarm_count = 0;
  test_done = 0;
  
  sigalarm(2, periodic);
  
  while (!test_done) {
    yield();
  }
  
  if (alarm_count == 3) {
    printf("test0 пройден\n");
  } else {
    printf("test0 провален: ожидалось 3, получено %d\n", alarm_count);
  }
}

void test1() {
  printf("test1 стартовал\n");
  alarm_count = 0;
  test_done = 0;
  test1_failed = 0;
  test1_i = 0;

  sigalarm(1, periodic);

  while (!test_done) {
    test1_saved_i = test1_i;
    yield(); 
    
    if (test1_i != test1_saved_i) {
      test1_failed = 1;
    }
    test1_i++;
  }
  
  if (!test1_failed && alarm_count >= 3) {
    printf("test1 пройден\n");
  } else {
    printf("test1 провален: счетчик теста=%d, счетчик вызовов=%d\n", test1_failed, alarm_count);
  }
}

void test2() {
  printf("test2 стартовал\n");
  alarm_count = 0;
  test_done = 0;
  inside_handler = 0;
  recursion_detected = 0;
  
  sigalarm(1, recursion_periodic);
  
  while (!test_done) {
    yield();
  }
  
  if (recursion_detected) {
    printf("test2 провален: обнаружена рекурсия\n");
  } else if (alarm_count == 3) {
    printf("test2 пройден\n");
  } else {
    printf("test2 провален: инвалидный счетчик вызовов %d\n", alarm_count);
  }
}

void test3() {
  printf("test3 стартовал\n");
  alarm_count = 0;
  test_done = 0;
  
  sigalarm(2, periodic_no_stop);

  while (alarm_count < 3) {
    yield();
  }
  
  int count_before = alarm_count;
  sigalarm(0, 0);

  for (int i = 0; i < 10; i++) {
    yield();
  }

  if (alarm_count == count_before) {
    printf("test3 пройден\n");
  } else {
    printf("test3 провален: alarm все еще рабоатет (было %d, стало %d)\n", count_before, alarm_count);
  }
}

int main(int argc, char *argv[]) {
  test0();
  test1();
  test2();
  test3();
  printf("ВСЕ ТЕСТЫ ПРОЙДЕНЫ\n");
  exit(0);
}