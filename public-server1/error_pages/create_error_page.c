#include <stdlib.h>
#include <stdio.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>

void show_explanational_message() {
	printf("To run: ./create_error_page error_code description");
	exit(1);
}

int create_new_page(char* name, int code, char desc[]) {
	char* filename = malloc(9 * sizeof(char));
	strcpy(filename, name);
	filename[3] = '.';
	filename[4] = 'h';
	filename[5] = 't';
	filename[6] = 'm';
	filename[7] = 'l';
	filename[8] = '\0';

	int fd = open(filename, O_CREAT | O_WRONLY | O_EXCL, 0644);
	if (fd < 0) {
		if (errno == EEXIST) {
			printf("ERROR: file %s already exists\n", filename);
		} else {
			printf("ERROR: couldn't create file %s ¯_(ツ)/¯\n", filename);
		}
		return (1);
	}
	dprintf(fd,
		"<!-- error %d -->\n"
		"<!DOCTYPE html>\n"
		"<html lang=\"en\">\n"
		"<head>\n"

		"	<script src=\"https://kit.fontawesome.com/c916b080f1.js\" crossorigin=\"anonymous\"></script>\n"
		"	<meta charset=\"UTF-8\">\n"
		"	<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">\n"
		"	<title>%d - %s</title>\n"
		"	<link rel=\"stylesheet\" href=\"css/style.css\">\n"
		"</head>\n"
		"<body>\n"
		"	<!-- home button -->\n"
		"	<a href=\"/index.html\" id=\"home-anchor\" style=\"transform: scale(2);\">\n"
		"		<i class=\"fa-solid fa-house\" id=\"home-button\"></i>\n"
		"	</a>\n"
		"	<div class=\"box\">\n"
		"		<h1 class=\"error_code\">%d</h1>	\n"
		"		<p class=\"error_description\">%s</p>\n"
		"	</div>\n"
		"</body>\n"
		"</html>",
		code, code, desc, code, desc);
	printf("SUCCESS: %s created successfully\n", filename);
	return (0);
}

int main(int argc, char* argv[]) {
	if (argc != 3) {
		show_explanational_message();
	}
	int code = atoi(argv[1]);
	if (code < 100 || code > 599) {
		show_explanational_message();
	}

	return (create_new_page(argv[1], code, argv[2]));
}