// things that are needed but dont appear in C99 (vfs uses these ones , Scott)

//counts the number of slashs in the string
int count_slashs(const char *string);
//removes '/' from str2 and dumps it in str1
char *slashless(char *str1,const char *str2);
// returns the number of chars till slashes '/'
size_t count_c(const char *string,int slashes);
// returns number of chars till '\0'
size_t count2end(const char *string);
// seperates a path with '/' into total parts (no checking)
char **seperate_path(const char *all,int total);
// cleanup (free) memory from seperate_path
void cleanup_path(char **args,int total);
