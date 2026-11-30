#include "autosave121_policy.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 assert(autosave121_normalize_slot(0,2)==0);
 assert(autosave121_normalize_slot(1,2)==1);
 assert(autosave121_normalize_slot(2,2)==2);
 assert(autosave121_normalize_slot(3,2)==0);
 assert(autosave121_notice_eligible(2,1000,7678,0,1));
 assert(!autosave121_notice_eligible(2,1000,7678,0,0));
 assert(autosave121_notice_eligible(3,1000,8000,7678,1));
 assert(!autosave121_notice_eligible(2,1000,10478,7678,1));
 assert(autosave121_notice_alpha(0)==255);
 assert(autosave121_notice_alpha(2300)==255);
 assert(autosave121_notice_alpha(2550)==127);
 assert(autosave121_notice_alpha(2800)==0);
 for(unsigned i=0;i<14;i++)for(unsigned j=0;j<6;j++)assert(strlen(autosave121_labels[i][j])>0);
 puts("122C policy: PASS");return 0;
}
