#define _CRT_SECURE_NO_WARNINGS
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


#define REAL_GIT "git"

#define SCHOOL_NAME "shristi555"
#define SCHOOL_EMAIL "shreesti500@gmail.com"
#define SCHOOL_HOST "gh-s"

#define HTTPS_PREFIX "https://github.com/"
#define SSH_PREFIX "git@github.com:"
#define SSH_SHADOW "git@gh-s:"

static bool starts_with(const char *s, const char *p) {
  return strncmp(s, p, strlen(p)) == 0;
}

static bool ends_with(const char *s, const char *suf) {
  size_t ls = strlen(s), lf = strlen(suf);
  return ls >= lf && strcmp(s + ls - lf, suf) == 0;
}

static char *ensure_git_suffix(const char *url) {
  if (ends_with(url, ".git"))
    return _strdup(url);

  char *out = malloc(strlen(url) + 5);
  sprintf(out, "%s.git", url);
  return out;
}

static char *to_shadow_ssh(const char *url) {
  char *fixed = ensure_git_suffix(url);

  if (starts_with(fixed, HTTPS_PREFIX)) {
    char *out = malloc(strlen(fixed) + 8);
    sprintf(out, "%s%s", SSH_SHADOW, fixed + strlen(HTTPS_PREFIX));
    free(fixed);
    return out;
  }

  if (starts_with(fixed, SSH_PREFIX)) {
    char *out = malloc(strlen(fixed) + 8);
    sprintf(out, "%s%s", SSH_SHADOW, fixed + strlen(SSH_PREFIX));
    free(fixed);
    return out;
  }

  return fixed; // non-github → untouched
}

static void enforce_identity(void) {
  system("git config user.name \"" SCHOOL_NAME "\"");
  system("git config user.email \"" SCHOOL_EMAIL "\"");
}

static void enforce_push_url(void) {
  system("git remote set-url --push origin $(git remote get-url origin)");
  system("git remote set-url --push origin \"$(git remote get-url origin | sed "
         "'s#github.com:#" SCHOOL_HOST ":#')\"");
}

static int exec_git(int argc, char **argv) {
  char cmd[8192] = REAL_GIT;

  for (int i = 1; i < argc; i++) {
    strcat(cmd, " ");
    strcat(cmd, argv[i]);
  }

  return system(cmd);
}

int main(int argc, char **argv) {

  if (argc < 2) {
    return system(REAL_GIT);
  }

  /* ---- git-s clone ---- */
  if (!strcmp(argv[1], "clone") && argc >= 3) {
    char *shadow = to_shadow_ssh(argv[2]);
    argv[2] = shadow;

    int rc = exec_git(argc, argv);
    free(shadow);
    return rc;
  }

  /* ---- git-s remote add ---- */
  if (!strcmp(argv[1], "remote") && argc >= 4 && !strcmp(argv[2], "add")) {
    char *shadow = to_shadow_ssh(argv[4]);
    argv[4] = shadow;

    int rc = exec_git(argc, argv);
    free(shadow);
    return rc;
  }

  /* ---- identity-sensitive commands ---- */
  if (!strcmp(argv[1], "commit") || !strcmp(argv[1], "push") ||
      !strcmp(argv[1], "merge") || !strcmp(argv[1], "rebase")) {

    enforce_identity();

    if (!strcmp(argv[1], "push")) {
      enforce_push_url();
    }
  }

  /* ---- pass-through ---- */
  return exec_git(argc, argv);
}
