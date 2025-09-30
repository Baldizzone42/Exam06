#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>

typedef struct s_client
{
	int id;
	char msg[37000];
} t_client;

t_client clients[2048];
fd_set read_set, write_set, current;
int max_fd = 0, gid = 0;
char send_buffer[400000], recv_buffer[400000];


void err(char *msg)
{
	if(msg)
		write(2, msg, strlen(msg));
	else
		write(2, "Fatal error", 11);
	write(2, "\n", 1);
	exit(1);
}

void send_to_all(int except)
{
	for(int fd = 0; fd < max_fd; fd++)
	{
		if(FD_ISSET(fd, &write_set) && fd != except)
		{
			if(send(fd, send_buffer, strlen(send_buffer), 0) == -1)
				err(NULL);
		}
	}
}

int main(int argc, char **argv)
{
	if(argc != 2)
		err("Wrong number of arguments");
	struct sockaddr_in server;
	int serverfd = socket(AF_INET, SOCK_STREAM, 0);
	if(serverfd == -1)
		err(NULL);
	FD_ZERO(&current);
	FD_ZERO(&write_set);
	FD_ZERO(&read_set); // ?? porque no inicializa read ?¿
	FD_SET(serverfd, &current);
	bzero(clients, sizeof(clients));
	bzero(server, sizeof(server));

	server.sin_family = AF_INET;
	server.sin_addr.s_addr = htonl(2130706433); 
	// prefiero hacer esto: server.sin_addr.s_addr = inet_addr("127.0.0.1"); o htonl(INADDR_ANY)
	server.sin_port = htons(atoi(argv[1]));
	if(bind(serverfd, (const struct sockaddr*)&server, sizeof(server)) == -1 ||
		listen(serverfd, 100) == -1)
			err(NULL);
	while(1)
	{
		read_set = current;
		write_set = current;
		if(select(max_fd + 1, &read_set, &write_set, NULL, NULL) == -1)
			continue;
		for(int fd = 0; fd <= max_fd; fd++)
		{
			if(fd == serverfd) // si el evento coincide con el serverfd, gestionar un nuevo cliente::::
			{
				int clientfd = accept(serverfd, (struct sockaddr *)&server, sizeof(server));
				if(clientfd == -1)
					continue;
				if(clientfd > max_fd)
					max_fd = clientfd;
				clients[clientfd].id = gid++;
				FD_SET(clientfd, &current);
				bzero(send_buffer, sizeof(send_buffer));
				sprintf(send_buffer, "server: client %d just arrived\n", clients[clientfd].id);
				send_to_all(clientfd);
				break;
			}
			else
			{
				int ret = recv(fd,recv_buffer, sizeof(recv_buffer), 0);
				if(ret <= 0) //// aqui se gestionan desconexiones de client:::::::::::
				{
					bzero(send_buffer, sizeof(send_buffer));
					sprintf(send_buffer, "server: client %d just left\n", fd);
					send_to_all(fd);
					FD_CLR(fd, &current);
					close(fd);
					bzero(clients[fd].msg, sizeof(clients[fd].msg));
					if(fd == max_fd)
					{
						while(max_fd > 0 && !FD_ISSET(max_fd, &current))
							max_fd--;
					}
					break;
				}
				else //// gestion del mesnaje que tenemos que enviar :::::::::::::::::::
				{
					int msg_len = strlen(clients[fd].msg);
					for(int i = 0; i < ret && msg_len < 37000 - 1; i++)
					{
						clients[fd].msg[msg_len++] = recv_buffer[i];
						if(recv_buffer[i] = '\n')
						{
							clients[fd].msg[msg_len - 1] = '\0';
							bzero(send_buffer, sizeof(send_buffer));
							sprintf(send_buffer, "client %d: %s\n", clients[fd].id, clients[fd].msg);
							send_to_all(fd);
							bzero(clients[fd].msg, sizeof(clients[fd].msg));
							msg_len = 0;
						}
					}
				}
			}
					
		}
	}
	return 0;
}





