// Server Application

#include<stdlib.h>
#include<unistd.h>
#include<string.h>
#include<fcntl.h>
#include<sys/socket.h>
#include<sys/stat.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<stdbool.h>
#include<stdio.h>

void SendFileToClient(int ClientSocket, char * FileName)
{
    int fd = 0;
    struct stat sobj;
    char Buffer[1024];
    int BytesRead = 0;
    char Header[64] = {'\0'};

    printf("FileName is : %s : %lu\n", FileName, strlen(FileName));
    fd = open(FileName, O_RDONLY);

    // Unable to open file
    if(fd < 0)
    {
        // Send error message to client
        write(ClientSocket, "ERR\n", 4);

        return;
    }

    stat(FileName, &sobj);

    // Header = "OK 1700";
    snprintf(Header, sizeof(Header), "OK %ld\n", (long)sobj.st_size);

    // Write header to Client
    write(ClientSocket, Header, strlen(Header));

    // Send actual file contents
    while(BytesRead = read(fd, Buffer, sizeof(Buffer)) > 0)
    {
        // Send the Data to client
        write(ClientSocket, Buffer, BytesRead);
    }
    close(fd);
}

//////////////////////////////////////////////////////////////////////////////////////////////////////
//
//  CommandLine Argument Application
//
//  1st Argument : Port Number   
//
//  ./server    9000
//  argv[0]     argv[1]
//////////////////////////////////////////////////////////////////////////////////////////////////////

int main(int argc, char * argv[])
{
    int ServerSocket = 0;
    int ClientSocket = 0;
    int Port = 0;
    int iRet = 0;

    char FileName[50] = {'\0'};
    pid_t pid = 0;

    struct sockaddr_in ServerAddr;
    struct sockaddr_in ClientAddr;

    socklen_t AddrLen = sizeof(ClientAddr);

    if((argc < 2) || (argc > 2))
    {
        printf("Unable to proceed as invalide number of arguments\n");
        printf("Please provide the port number\n");

        return -1;
    }

    //  Port Number of Server
    Port = atoi(argv[1]);

    //////////////////////////////////////////////////////////////////////////////////////////////////////
    // Step 1 : Create TCP Socket
    //////////////////////////////////////////////////////////////////////////////////////////////////////

    ServerSocket = socket(AF_INET, SOCK_STREAM, 0);

    if(ServerSocket < 0)
    {
        printf("Unable to create server socket\n");
        return -1;
    }

    //////////////////////////////////////////////////////////////////////////////////////////////////////
    // Step 2 : Bind Socket to IP and Port
    //////////////////////////////////////////////////////////////////////////////////////////////////////

    memset(&ServerAddr, 0, sizeof(ServerAddr));

    // Initalize the Structure
    ServerAddr.sin_family = AF_INET;
    ServerAddr.sin_port = htons(Port);
    ServerAddr.sin_addr.s_addr = INADDR_ANY;

    iRet = bind(ServerSocket, (struct sockaddr *)&ServerAddr, sizeof(ServerAddr));

    if(iRet == -1)
    {
        printf("Unable to Bind\n");
        close(ServerSocket);
        return -1;
    }

    //////////////////////////////////////////////////////////////////////////////////////////////////////
    // Step 3 : Listen For Client Connections
    //////////////////////////////////////////////////////////////////////////////////////////////////////
    
    iRet = listen(ServerSocket, 11);

    if(iRet == -1)
    {
        printf("Server unable to listen the request\n");
        close(ServerSocket);
        return -1;
    }

    printf("Server is running on Port : %s\n", argv[1]);

    //////////////////////////////////////////////////////////////////////////////////////////////////////
    // Loop which accepts client requests continously
    //////////////////////////////////////////////////////////////////////////////////////////////////////

    // Loop to accept multiple client request
    while(1)
    {
        //////////////////////////////////////////////////////////////////////////////////////////////////////
        // Step 4 : Accept the Client Request
        //////////////////////////////////////////////////////////////////////////////////////////////////////

        memset(&ClientAddr, 0, sizeof(ClientAddr));

        printf("Server is waiting for client request\n");

        ClientSocket = accept(ServerSocket, (struct sockaddr *)&ClientAddr, &AddrLen);

        if(ClientSocket < 0)
        {
            printf("Unable to accept client request\n");
            continue;       // back to while
        }

        printf("Client gets connected to : %s\n", inet_ntoa(ClientAddr.sin_addr));

        //////////////////////////////////////////////////////////////////////////////////////////////////////
        // Step 5 : Create new Process to handle client request
        //////////////////////////////////////////////////////////////////////////////////////////////////////

        pid = fork();

        if(pid < 0)
        {
            printf("Unable to create a new process for a client request\n");

            close(ClientSocket);

            continue;       // back to while
        }

        // New process gets created for client
        if(pid == 0)
        {
            printf("New process is created for client request\n");

            close(ServerSocket);

            iRet = read(ClientSocket, FileName, sizeof(FileName));

            printf("Requested file by clinet: %s\n",FileName);

            FileName[strcspn(FileName, "\r\n")] = '\0';

            SendFileToClient(ClientSocket, FileName);

            close(ClientSocket);

            printf("File transfer done and client disconnected");
            
            exit(0);    // Kill the child process
        
        }// End of if(fork)
        else    // Parent process (server)
        {
            close(ClientSocket);
        }// End of else

    }// End of while

    close(ServerSocket);

    return 0;
}// End of Main