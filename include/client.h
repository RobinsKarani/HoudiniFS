#ifndef CLIENT_H
#define CLIENT_H

/* Client subcommands */
int cmd_upload(int argc, char *argv[]);
int cmd_download(int argc, char *argv[]);
int cmd_list(int argc, char *argv[]);
int cmd_expire(int argc, char *argv[]);
int cmd_burn(int argc, char *argv[]);
int cmd_local_burn(int argc, char *argv[]);
int cmd_ping(int argc, char *argv[]);

/* Prints general CLI help message */
void print_help(const char *prog_name);

#endif /* CLIENT_H */
