#include "string.h"
#include "malloc.h"
#include "diag.h"
#include "extras.h"

int count_slashs(const char *string){
	int a,slashs=0;
	for(a=0;string[a]!=0;a++){
		if(string[a] == '/'){
			slashs++;
		}
	}
	return slashs;
}

char *slashless(char *str1,const char *str2){
	int a;
	int b;
	
	for(a=0,b=0;str2[b]!='\0';b++){
		if(str2[b] != '/'){
			str1[a] = str2[b];
			a++;
		}
	}
	str1[a] = '\0';
	return str1;
}

size_t count_c(const char *string, int slashs){
	int i=0,a;
	for(a=0;a<=slashs;a++){
		while(string[i] != '/' && string[i] != '\0' && string[i] != '\n') i++;
		i++;
	}
	return i;
}
size_t count2end(const char *string){
	int i=0;
	while(string[i] != '\0') i++;
	return i;
}

char **seperate_path(const char *all,int total){
	int i;
	int count=0;
	int place=0;
	int slashs = count_slashs(all);
	char **args;

	args = (char **)malloc((sizeof(char *))*(total));
	
	for(i=0;i<(total-1);i++){
		count = count_c(&all[place],(slashs-total+i+1));
		args[i] = (char *)malloc(sizeof(char)*(count+1));
		strncpy(args[i],&all[place],count);
		args[i][count] = '\0';
		place += count;
	}
	count = count2end(&all[place]);
	args[total-1] = malloc(sizeof(char)*count+1);
	strcpy(args[total-1],&all[place]);
	return args;
}

void cleanup_path(char **args,int total){
	int i;

	if(args != NULL){
		for(i=0;i<total;i++){
			if(args[i] != NULL){
				free(args[i]);
			}
		}
		free(args);
	}
}
