#define _POSIX_C_SOURCE 200809L

#include "settings.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>


struct Settings extract_arguments(int argc, char *argv[]) 
{
    struct Settings settings = {
        .host = NULL,
        .port = 0
    };

    int option;
    while((option = getopt(argc, argv, "H:P:")) != -1) {
        
        switch(option) {
            case 'H':
                settings.host = optarg;
                break;

            case 'P': {
                char *end;
                errno = 0;
                long value = strtol(optarg, &end, 10);

                if(end == optarg || errno != 0 || value < 1 || value > 65535 || *end != '\0') {
                    fprintf(stderr, "Port number is incorrect\n");
                    exit(EXIT_FAILURE);
                }
                settings.port = value;
                break;
            }
        }

    }
    fprintf(stderr, "Host: %s\nPort %d\n", settings.host, settings.port);

    return settings;

}