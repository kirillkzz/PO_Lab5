#include <iostream>
#include <string>
#include <sstream>
#include <fstream>
#include <vector>
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

string readFile(const string& path) {
    ifstream file(path, ios::binary);
    if (!file.is_open()) return "";
    ostringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

void sendHttpResponse(SOCKET clientSocket, const string& statusCode, const string& contentType, const string& body) {
    ostringstream response;
    response << "HTTP/1.1 " << statusCode << "\r\n";
    response << "Content-Length: " << body.size() << "\r\n";
    response << "Content-Type: " << contentType << "\r\n";
    response << "Connection: close\r\n\r\n";
    response << body;
    
    string respStr = response.str();
    send(clientSocket, respStr.c_str(), respStr.length(), 0);
}

void handleHttpRequest(SOCKET clientSocket) {
    char buffer[4096];
    int bytesReceived = recv(clientSocket, buffer, sizeof(buffer) - 1, 0);
    
    if (bytesReceived <= 0) {
        return;
    }
    
    buffer[bytesReceived] = '\0';
    istringstream requestStream(buffer);
    string method, path, version;
    requestStream >> method >> path >> version;
    
    if (method != "GET") {
        sendHttpResponse(clientSocket, "405 Method Not Allowed", "text/plain", "Only GET method is supported.");
        return;
    }
    
    if (path == "/") {
        path = "/index.html";
    }
    
    string filePath = "static" + path;
    string fileContent = readFile(filePath);
    
    if (fileContent.empty()) {
        string errorBody = "<html><body><h1>404 Not Found</h1><p>The requested URL was not found on this server.</p></body></html>";
        sendHttpResponse(clientSocket, "404 Not Found", "text/html", errorBody);
    } else {
        string contentType = "text/html";
        if (filePath.find(".css") != string::npos) contentType = "text/css";
        else if (filePath.find(".js") != string::npos) contentType = "application/javascript";
        
        sendHttpResponse(clientSocket, "200 OK", contentType, fileContent);
    }
}

int main() {
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
    
    SOCKET listeningSocket = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in serverHint;
    serverHint.sin_family = AF_INET;
    serverHint.sin_port = htons(8080);
    serverHint.sin_addr.s_addr = INADDR_ANY;
    
    bind(listeningSocket, (sockaddr*)&serverHint, sizeof(serverHint));
    listen(listeningSocket, SOMAXCONN);
    
    fd_set masterSet;
    FD_ZERO(&masterSet);
    FD_SET(listeningSocket, &masterSet);
    
    cout << "Non-blocking HTTP Server is running on http://localhost:8080\n";
    
    while (true) {
        fd_set copySet = masterSet;
        int socketCount = select(0, &copySet, nullptr, nullptr, nullptr);
        
        for (int i = 0; i < socketCount; i++) {
            SOCKET sock = copySet.fd_array[i];
            
            if (sock == listeningSocket) {
                SOCKET clientSocket = accept(listeningSocket, nullptr, nullptr);
                FD_SET(clientSocket, &masterSet);
            } else {
                handleHttpRequest(sock);
                closesocket(sock);
                FD_CLR(sock, &masterSet);
            }
        }
    }
    
    closesocket(listeningSocket);
    WSACleanup();
    return 0;
}