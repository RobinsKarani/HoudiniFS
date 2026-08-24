#ifndef SHREDDER_H
#define SHREDDER_H

/* Securely overwrites file content with zero bytes, flushes to disk,
   and unlinks the file to ensure zero forensic recoverability.
   Returns 0 on success, -1 on error. */
int secure_shred_and_unlink(const char *filepath);

#endif /* SHREDDER_H */
