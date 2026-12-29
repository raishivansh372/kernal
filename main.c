/* This is a linux kernal constribution by me this is also caried eith gnu2 licenece 
firstly i wanna have already test hello world of a kernal this is the proof
*/
#include <stdio.h>
#include<time.h>
#include<math.h>
#include <string.h>
#include<stdlib.h>
#include<errno.h>
#include<assert.h>
#include<stdbool.h>
#include<float.h>
#include<stdint.h>

 /* this is all are default header file no header file i have create also it is on gnu 2.0 public lincence so you can also modify it if you write your name down */
 
 , /* if you dont know this main thing that compiler start reading from */
 
int main(int argc, char *argv[]) {

    if(argc < 2) {
    
        printf("Usage: %s \"search query\"\n", argv[0]);
        return 1;
    }

    char command[1024];
    char query[512] = "";

    // Combine all args into one query string
    for(int i = 1; i < argc; i++) {
        strcat(query, argv[i]);
        if(i < argc - 1) strcat(query, "+"); // DDG uses + for spaces
    }

    // Build curl command for DuckDuckGo HTML search
    snprintf(command, sizeof(command),
        "curl -s 'https://duckduckgo.com/html/?q=%s' | "
        "grep -oP '(?<=result__a\">).*?(?=</a>)' | "
        "head -10", query);

    printf("=== DuckDuckGo Results for: %s ===\n", query);
    system(command); // runs the curl+grep pipeline

    return 0;
}
/* this code is for using duckduck go browser in even terminal my also can does this with many features also you can cheack out here

https://github.com/raishivansh372/pinex.git

if you feel my work good then if you can made it better then please