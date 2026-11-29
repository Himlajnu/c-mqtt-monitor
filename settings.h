#ifndef SETTINGS_H
#define SETTINGS_H

struct Settings {
    const char *host;
    int port;
    const char *log_file;
};

struct Settings extract_arguments(int argc, char *argv[]);

#endif