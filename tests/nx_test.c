#include "../source/nx_convert.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char **argv) {
    char report[1024];
    if(argc!=4)return 2;
    char title[128],progress[24];
    nx_source_meta(argv[1],title,sizeof(title),progress,sizeof(progress));
    printf("%s | %s\n",title,progress);
    int rc=nx_export(argv[1],argv[2],atoi(argv[3]),report,sizeof(report));
    puts(report);return rc?1:0;
}
