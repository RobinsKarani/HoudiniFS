#ifndef SERVER_H
#define SERVER_H

/* Background expiry reaper thread function */
void *reaper_thread(void *arg);

/* Client connection handler thread function */
void *client_handler_thread(void *arg);

#endif /* SERVER_H */
