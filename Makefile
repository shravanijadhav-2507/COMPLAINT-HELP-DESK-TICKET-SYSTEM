# Group 7: Complaint / Help-desk Ticket System

CC ?= gcc
CFLAGS = -Wall -Wextra -std=c99 -g -Isrc -I.

APP_SRCS = src/utils.c src/comments.c src/queue.c src/bst.c src/staff.c src/sort.c src/report.c src/db.c src/ticket.c src/main.c

# Override MYSQL_CFLAGS / MYSQL_LIBS as needed per OS.
# Windows (MySQL Server 8.0 + Dev-Cpp MinGW64):
#   MYSQL_CFLAGS = -I"C:/Program Files/MySQL/MySQL Server 8.0/include"
#   MYSQL_LIBS   = -L"C:/Program Files/MySQL/MySQL Server 8.0/lib" -lmysql
# Linux / WSL:
#   MYSQL_CFLAGS = $(shell mysql_config --cflags)
#   MYSQL_LIBS   = $(shell mysql_config --libs)
# macOS:
#   MYSQL_CFLAGS = -I/usr/local/mysql/include
#   MYSQL_LIBS   = -L/usr/local/mysql/lib -lmysqlclient -Wl,-rpath,/usr/local/mysql/lib

MYSQL_CFLAGS ?=
MYSQL_LIBS   ?= -lmysqlclient

.PHONY: all clean

all: helpdesk

helpdesk: $(APP_SRCS)
	$(CC) $(CFLAGS) $(MYSQL_CFLAGS) $(APP_SRCS) -o helpdesk $(MYSQL_LIBS)

clean:
	rm -f helpdesk helpdesk.exe *.o
