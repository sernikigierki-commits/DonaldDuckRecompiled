__attribute__((weak)) int replaced_body(void){return 11;}
int retained_original(void) __attribute__((alias("replaced_body")));
