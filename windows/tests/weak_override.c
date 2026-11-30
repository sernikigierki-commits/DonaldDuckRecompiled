#include <assert.h>
#include <stdio.h>
extern int retained_original(void);
int replaced_body(void){return 22;}
int main(void){assert(replaced_body()==22);assert(retained_original()==11);puts("PASS: strong menu override and retained original alias resolve separately");return 0;}
