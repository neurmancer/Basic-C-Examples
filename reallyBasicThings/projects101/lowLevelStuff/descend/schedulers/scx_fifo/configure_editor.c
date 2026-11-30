#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

/* Paths can contain quotes, backslashes or control characters: escape JSON. */
static void json_string(FILE *out, const char *s)
{
    fputc('"', out);
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"' || c == '\\') {
            fputc('\\', out);
            fputc(c, out);
        } else if (c < 0x20) {
            fprintf(out, "\\u%04x", c);
        } else {
            fputc(c, out);
        }
    }
    fputc('"', out);
}

static void argument(FILE *out, const char *value)
{
    fputs(", ", out);
    json_string(out, value);
}

static void include_arg(FILE *out, const char *root, const char *suffix)
{
    fputs(", \"-I", out);
   
    for (const unsigned char *p = (const unsigned char *)root; *p; p++) {
        if (*p == '"' || *p == '\\') fputc('\\', out);
        if (*p < 0x20) fprintf(out, "\\u%04x", *p);
        else fputc(*p, out);
    }
    fputs(suffix, out);
    fputc('"', out);
}

static void entry(FILE *out, const char *cwd, const char *root,
                  const char *arch, const char *compiler, int bpf)
{
    fputs("  {\"directory\": ", out);
    json_string(out, cwd);
    fputs(", \"file\": ", out);
    json_string(out, bpf ? "fifo.bpf.c" : "fifo.c");
    fputs(", \"arguments\": [", out);
    json_string(out, bpf ? compiler : "cc");
    if (bpf) {
        argument(out, "-target"); argument(out, "bpf");
        fputs(", \"-D__TARGET_ARCH_", out);
        /* TARGET_ARCH comes from uname and contains no JSON special chars. */
        fputs(arch, out); fputc('"', out);
        argument(out, "-O2"); argument(out, "-g");
    } else {
        argument(out, "-std=gnu11");
    }
    include_arg(out, root, "/scheds/include");
    include_arg(out, root, "/scheds/include/bpf-compat");
    include_arg(out, root, "/scheds/include/lib");
    include_arg(out, root, "/scheds/vmlinux");
    fputs(", \"-I", out);
    /* These paths consist of the same escaped root and the architecture. */
    /* Use a separate -I argument to reuse the JSON string escaping helper. */
    fputs("build\"", out);
    argument(out, "-I");
    size_t n = (size_t)snprintf(NULL, 0, "%s/scheds/vmlinux/arch/%s", root, arch) + 1;
    char *path = malloc(n);
    if (!path) { perror("malloc"); exit(1); }
    snprintf(path, n, "%s/scheds/vmlinux/arch/%s", root, arch);
    argument(out, path);
    free(path);
    argument(out, "-c"); argument(out, bpf ? "fifo.bpf.c" : "fifo.c");
    fputs("]}", out);
}

int main(int argc, char **argv)
{
    if (argc != 4) {
        fprintf(stderr, "Usage: %s SCX_DIR TARGET_ARCH BPF_CLANG\n", argv[0]);
        return(1);
    }
    char *cwd = getcwd(NULL, 0);
    
    if (!cwd) { perror("getcwd"); return(1); }
    
    FILE *out = fopen("compile_commands.json", "w");
    
    if (!out) { perror("compile_commands.json"); free(cwd); return(1); }
    
    fputs("[\n", out);
    
    entry(out, cwd, argv[1], argv[2], argv[3], 1);
    
    fputs(",\n", out);
    
    entry(out, cwd, argv[1], argv[2], argv[3], 0);
    
    fputs("\n]\n", out);
    
    free(cwd);
    
    if (fclose(out) != 0) { perror("compile_commands.json"); return(1); }
    
    return(0);
}
