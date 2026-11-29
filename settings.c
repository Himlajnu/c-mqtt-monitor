#define _POSIX_C_SOURCE 200809L

#include "settings.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <stdlib.h>


struct Settings extract_arguments(int argc, char *argv[]) 
{
    struct Settings settings = {
        .host = "localhost",
        .port = 1883,
        .log_file = NULL
    };

    int option;
    while((option = getopt(argc, argv, "H:P:o:h")) != -1) {
        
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
            case 'o': {
                settings.log_file = optarg;
                break;
            }
            case 'h': {
                printf("Usage %s [options]\n\n", argv[0]);
                printf("  -H HOST Broker host (default: localhost)\n");
                printf("  -P PORT Broker port (default: 1883)\n");
                printf("  -o FILE Log received information and alerts to FILE\n");
                printf("  -h      Show this help message\n");
                printf("Example: [executable] -H localhost -P 1900 -o monitorlog1.log\n");
                exit(EXIT_SUCCESS);
            }

            default:
            fprintf(stderr, "Use %s -h for help\n", argv[0]);
            exit(EXIT_FAILURE);
        }

    }
    fprintf(stderr, "Host: %s\nPort %d\n", settings.host, settings.port);

    if (optind < argc) {
        fprintf(stderr, "Unexpected argument: %s\n", argv[optind]);
        exit(EXIT_FAILURE);
    }
    if (settings.host[0] == '\0') {
        fprintf(stderr, "Host cannot be empty\n");
        exit(EXIT_FAILURE);
    }
    if(settings.log_file != NULL && settings.log_file[0] == '\0') {
        fprintf(stderr, "Log-file path cannot be empty\n");
        exit(EXIT_FAILURE);
    }

    return settings;

}