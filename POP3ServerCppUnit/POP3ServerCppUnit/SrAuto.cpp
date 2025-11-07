#include <stdio.h>

#include "const.h"
#include "SrAuto.h"
#include "dirent.h"
#include "PlayfairCipher.h"

bool g_ProgramEnd = false;

#define StandardMessageCoding 0x00

char* users[4] = {"KRSTO", "ALEKSANDAR", "STEFAN", "MILAN"};
char* passwords[4] = {"ABCD", "ABCDEF", "ABCDEFGH", "ABCDEFGHIJ"};
const char* blacklisted_users[3] = {"blockeduser", "hacker", "malicious"};
int user_index;
int NN;
bool m_ShuttingDown;

bool is_blacklisted(const char* username) {
	for (int i = 0; i < 3; ++i) {
		if (strcmp(username, blacklisted_users[i]) == 0) {
			return true;
		}
	}
	return false;
}

SrAuto::SrAuto() : FiniteStateMachine(SR_AUTOMATE_TYPE_ID, SR_AUTOMATE_MBX_ID, 0, 8, 1) {}

SrAuto::~SrAuto() {}

uint8 SrAuto::GetMbxId() {
	return SR_AUTOMATE_MBX_ID;
}

uint32 SrAuto::GetObject() {
	return GetObjectId();
}

MessageInterface *SrAuto::GetMessageInterface(uint32 id) {
	return &StandardMsgCoding;
}

void SrAuto::SetDefaultHeader(uint8 infoCoding) {
	SetMsgInfoCoding(infoCoding);
	SetMessageFromData();
}

void SrAuto::SetDefaultFSMData() {
	SetDefaultHeader(StandardMessageCoding);
}

void SrAuto::NoFreeInstances() {
	printf("[%d] SrAuto::NoFreeInstances()\n", GetObjectId());
}

void SrAuto::Reset() {
	printf("[%d] SrAuto::Reset()\n", GetObjectId());
}


void SrAuto::Initialize() {
	SetState(FSM_SR_IDLE);	
	
	InitEventProc(FSM_SR_IDLE, MSG_Set_All, (PROC_FUN_PTR)&SrAuto::FSM_Sr_Idle );
	InitEventProc(FSM_SR_AUTHORISING_USERNAME, MSG_MSG, (PROC_FUN_PTR)&SrAuto::FSM_Sr_Authorising_username );
	InitEventProc(FSM_SR_AUTHORISING_PASS, MSG_MSG, (PROC_FUN_PTR)&SrAuto::FSM_Sr_Authorising_pass );
	InitEventProc(FSM_SR_MAIL_CHECK, MSG_MSG, (PROC_FUN_PTR)&SrAuto::FSM_Sr_Mail_Check );
	InitEventProc(FSM_SR_SENDING, MSG_MSG, (PROC_FUN_PTR)&SrAuto::FSM_Sr_Sending );
	InitEventProc(FSM_SR_DELETING, MSG_MSG, (PROC_FUN_PTR)&SrAuto::FSM_Sr_Deleting );
	InitEventProc(FSM_SR_DISCONNECT, MSG_MSG, (PROC_FUN_PTR)&SrAuto::FSM_Sr_Disconnect );
	InitEventProc(FSM_SR_LAST_STATE, MSG_Sock_Disconected, (PROC_FUN_PTR)&SrAuto::FSM_Sr_Last_State );
}

void SrAuto::FSM_Sr_Idle(){
	printf("\n***************************************\n");
	printf("****************SR_IDLE****************\n");
	printf("***************************************\n");

	int c;
	WSADATA wsaData;

    if (WSAStartup(MAKEWORD(2,2), &wsaData) != 0)
    {
        printf("WSAStartup failed with error: %d\n", WSAGetLastError());
        return;
    }

    m_Server_Socket = socket(AF_INET , SOCK_STREAM , 0);
    if (m_Server_Socket == -1)
    {
        printf("Could not create socket\n");
    }
    puts("Socket created");

    server.sin_family = AF_INET;
    server.sin_addr.s_addr = INADDR_ANY;
    server.sin_port = htons(PORT);

	int opt = 1;
	setsockopt(m_Server_Socket, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));


    if( bind(m_Server_Socket,(struct sockaddr *)&server , sizeof(server)) < 0)
    {
		printf("WSAStartup failed with error: %d\n", WSAGetLastError());
        perror("bind failed. Error\n");
        return;
    }
    puts("bind done");

    listen(m_Server_Socket , 3);

    puts("Waiting for incoming connections...");
    c = sizeof(struct sockaddr_in);

    m_Client_Socket = accept(m_Server_Socket, (struct sockaddr *)&client, (int*)&c);
    if (m_Client_Socket < 0)
    {
        perror("accept failed\n");
        return;
    }
    puts("Connection accepted");

	// Enkripcija poruke  //
	std::string plain = "+OK\r\n";
	std::string encrypted = encryptPlayfair(plain);

	if( send(m_Client_Socket , encrypted.c_str() , encrypted.length(), 0) < 0)
	{
		puts("Send failed\n");
		return;
	}

	SetState(FSM_SR_AUTHORISING_USERNAME);

	m_hThread = CreateThread(NULL, 0, ServerListener, (LPVOID) this, 0, &m_nThreadID); 
	m_ShuttingDown = false;
	if (m_hThread == NULL) 
	{
		closesocket(m_Server_Socket);
		m_Server_Socket = INVALID_SOCKET;
		return ;
	}
}

void SrAuto::FSM_Sr_Authorising_username(){
	printf("\n****************************************************\n");
	printf("****************AUTHORISING_USERNAME****************\n");
	printf("****************************************************\n");
	int user_valid = 0;

	char* data = new char[255];
	uint8* buffer = GetParam(PARAM_DATA);
	uint16 size = buffer[2];

	memcpy(data, buffer + 4, size);
	data[size] = 0;
	printf("[ENCRYPTED USER] %s\n", data);

	// Dekripcija poruke USER user\r\n //
	std::string decrypted = decryptPlayfair(data);
	strcpy(data, decrypted.c_str());

	printf("[DECRYPTED USER] %s", data);
	char* username = data + 5;
	username[strcspn(username, "\r\n")] = '\0';

	// Provjera da li je User na listi zabranjenih korisnika //
	if (is_blacklisted(username)) 
	{
		std::string reply = "-ERROR\r\n";
		std::string encrypted = encryptPlayfair(reply);
		send(m_Client_Socket, encrypted.c_str(), encrypted.length(), 0);
		SetState(FSM_SR_IDLE);
		return;
	}

	// Trazenje Usera u listi korisnika //
	for(int i = 0; i < NUM_USERS; i++)
	{
		if(strcmp(username, users[i]) == 0) 
		{
			user_valid = 1;
			user_index = i;
			break;
		}
	}

	// Ako je sve ok idemo u stanje auth_pass ako nije idemo u sr_idle
	std::string reply;
	if(user_valid)
	{
		reply = "+OK\r\n";
		SetState(FSM_SR_AUTHORISING_PASS);
	}
	else
	{
		reply = "-ERROR\r\n";
		SetState(FSM_SR_IDLE);
		PrepareNewMessage(0x00, MSG_Set_All);
		SetMsgToAutomate(SR_AUTOMATE_TYPE_ID);
		SetMsgObjectNumberTo(0);
		SendMessage(SR_AUTOMATE_MBX_ID);
	}

	// U oba slucaja saljemo odgovor klijentu
	std::string encrypted = encryptPlayfair(reply);
	if( send(m_Client_Socket , encrypted.c_str() , encrypted.length(), 0) < 0)
	{
		puts("Send failed\n");
		return;
	}

	delete[] data;
}


void SrAuto::FSM_Sr_Authorising_pass(){
	printf("\n****************************************************\n");
	printf("****************AUTHORISING_PASSWORD****************\n");
	printf("****************************************************\n");
	int pass_valid = 0;

	char* data = new char[255];
	uint8* buffer = GetParam(PARAM_DATA);
	uint16 size = buffer[2];

	memcpy(data,buffer + 4,size);
	data[size]=0;
	printf("[ENCRYPTED PASS] %s\n", data);

	// Dekripcija poruke PASS pass\r\n 
	std::string decrypted = decryptPlayfair(data);
	strcpy(data, decrypted.c_str());

	printf("[DECRYPTED PASS] %s", data);

	char* password = data + 5;
	password[strcspn(password, "\r\n")] = '\0';


	// Provjera da li sifra odgovara useru 
	if(strcmp(password, passwords[user_index]) == 0) 
	{
		pass_valid = 1;
	}
	
	// Ako je sve ok onsta idemo u stanje mail_check ako nije sr_idle
	std::string reply;
	if (pass_valid) 
	{
		reply = "+OK\r\n";
		SetState(FSM_SR_MAIL_CHECK);
	} 
	else 
	{
		reply = "-ERROR\r\n";
		SetState(FSM_SR_IDLE);
		PrepareNewMessage(0x00, MSG_Set_All);
		SetMsgToAutomate(SR_AUTOMATE_TYPE_ID);
		SetMsgObjectNumberTo(0);
		SendMessage(SR_AUTOMATE_MBX_ID);
	}
	
	// U oba slucaja saljemo enkriptovanu poruku klijentu
	std::string encrypted = encryptPlayfair(reply);
	if (send(m_Client_Socket, encrypted.c_str(), encrypted.length(), 0) < 0) 
	{
		puts("Send failed\n");
		return;
	}

	delete[] data;
}


void Mail_Info(unsigned char* arg) {
    DIR *dr;
    struct dirent *de;
    FILE* file;

    int file_count = 0;
    int total_size = 0;

    const char* mailbox_dir = "MailBox";
    char full_path[512];

    dr = opendir(mailbox_dir);
    if (dr == NULL) 
	{
        printf("Could not open MailBox directory\n");
        arg[0] = 0;
        arg[1] = 0;
        return;
    }

    while ((de = readdir(dr)) != NULL) 
	{
		if (strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0) 
		{ 
			sprintf_s(full_path, sizeof(full_path), "%s/%s", mailbox_dir, de->d_name);

			file = fopen(full_path, "rb");
			if (file) {
				fseek(file, 0, SEEK_END);
				total_size += ftell(file);
				fclose(file);
				file_count++;
			}
		}
    }

    closedir(dr);

    NN = file_count;
    arg[0] = file_count;
    arg[1] = total_size;
}

void SrAuto::FSM_Sr_Mail_Check(){
	printf("\n******************************************\n");
	printf("****************MAIL_CHECK****************\n");
	printf("******************************************\n");

	char* data = new char[255];
	uint8* buffer = GetParam(PARAM_DATA);
	uint16 size = buffer[2];

	memcpy(data, buffer + 4, size);
	data[size] = 0;
	printf("[ENCRYPTED STAT] %s\n", data);

	// Dekripcija komande STAT
	std::string decrypted = decryptPlayfair(data);
	strcpy(data, decrypted.c_str());

	printf("[DECRYPTED STAT] %s", data);

	unsigned char args[2];
	Mail_Info(&args[0]);

	char message[64];
	char argument_t[16], argument_t1[16];

	strcpy(message, "+OK ");
	strcat(message, itoa(args[0], argument_t, 10));
	strcat(message, " ");
    strcat(message, itoa(args[1], argument_t1, 10));
	strcat(message, "\r\n");

	// Enkripcija odgovora STAT
	std::string encrypted = encryptPlayfair(message);

	if (send(m_Client_Socket, encrypted.c_str(), encrypted.length(), 0) < 0)
	{
		puts("Send failed\n");
		return;
	}

	if(args[0] > 0){
		SetState(FSM_SR_SENDING);
	}
	else
		SetState(FSM_SR_DISCONNECT);

	delete[] data;
}

void SrAuto::FSM_Sr_Sending() {
	printf("\n***************************************\n");
    printf("****************SENDING****************\n");
	printf("***************************************\n");

    uint8* buffer = GetParam(PARAM_DATA);
    uint16 size = buffer[2];

    char data[256];
    memcpy(data, buffer + 4, size);
    data[size] = '\0';
    printf("[ENCRYPTED RETR] %s\n", data);

    // Dekripcija komande RETR
    std::string decrypted = decryptPlayfair(data);
    printf("[DECRYPTED RETR] %s\n", decrypted.c_str());

    DIR* dr = opendir("MailBox");
    if (!dr) {
        puts("Could not open MailBox directory");
        return;
    }

    struct dirent* de;
    FILE* file = nullptr;
    int i = 0;
    std::string message;

    while ((de = readdir(dr)) != nullptr) {
        if (strcmp(de->d_name, ".") == 0 || strcmp(de->d_name, "..") == 0)
            continue;

        if (++i == NN) {
            char full_path[512];
            sprintf_s(full_path, sizeof(full_path), "MailBox/%s", de->d_name);

            file = fopen(full_path, "rb");
            if (!file) {
                printf("Failed to open file: %s\n", full_path);
                closedir(dr);
                return;
            }

            fseek(file, 0, SEEK_END);
            long mail_size = ftell(file);
            fseek(file, 0, SEEK_SET);

            std::string mail_content(mail_size, '\0');
            fread(&mail_content[0], 1, mail_size, file);
            fclose(file);

            char size_str[16];
            sprintf(size_str, "%ld", mail_size);

            message = "+OK ";
            message += size_str;
            message += " octets\r\n";
            message += mail_content;
            message += "\r\n.\r\n";

            break;
        }
    }

    closedir(dr);

    // Enkripcija sadržaja mejla
    std::string encrypted = encryptPlayfair(message);

    if (send(m_Client_Socket, encrypted.c_str(), encrypted.length(), 0) < 0) {
        puts("Send failed");
        return;
    }

    SetState(FSM_SR_DELETING);
}


void SrAuto::FSM_Sr_Deleting(){
	printf("\n****************************************\n");
	printf("****************DELETING****************\n");
	printf("****************************************\n");

	char* data = new char[255];
	uint8* buffer = GetParam(PARAM_DATA);
	uint16 size = buffer[2];

	memcpy(data,buffer + 4,size);
	data[size] = 0;
	printf("[ENCRYPTED DELE] %s\n", data);

	// Dekripcija komande DELE
	std::string decrypted = decryptPlayfair(data);
	strcpy(data, decrypted.c_str());

	printf("[DECRYPTED DELE] %s", data);

	DIR* dr = opendir("MailBox");
	if (!dr) 
	{
		printf("Could not open MailBox directory\n");
		return;
	}

	struct dirent* de;
	FILE* file;
	int i = 0;
	char full_path[512];
	char message[255];

	while ((de = readdir(dr)) != NULL) 
	{
		if (strcmp(de->d_name, ".") != 0 && strcmp(de->d_name, "..") != 0) 
		{
			if (++i == NN) 
			{
				printf("%s\n", de->d_name);
				sprintf_s(full_path, sizeof(full_path), "MailBox/%s", de->d_name);

				if (remove(full_path) == 0)
					printf("File removed successfully\n");
				else
					printf("Unable to delete file\n");
			}
		}
	}

	strcpy(message, "+OK\r\n");

	// Enkripcija +OK
	std::string encrypted = encryptPlayfair(message);
	
	if (send(m_Client_Socket, encrypted.c_str(), encrypted.length(), 0) < 0) {
		puts("Send failed\n");
		return;
	}

	closedir(dr);

	NN--;
	if (NN > 0)
		SetState(FSM_SR_SENDING);
	else
		SetState(FSM_SR_DISCONNECT);

	delete[] data;
}



void SrAuto::FSM_Sr_Disconnect(){
	printf("\n******************************************\n");
	printf("****************DISCONNECT****************\n");
	printf("******************************************\n");

	/*char message[50];
	strcpy(message, "+OK\r\n");
	
	//Enkripcija odgovora QUIT
	std::string encrypted = encryptPlayfair(message);

	if(send(m_Client_Socket, encrypted.c_str(), encrypted.length(), 0) < 0)
	{
		puts("Send failed\n");
		return;
	}*/
	
	// Zatvaranje konekcije
	m_ShuttingDown = true;
	shutdown(m_Client_Socket, 2);
	shutdown(m_Server_Socket, 2);

	CloseHandle(m_hThread);
	closesocket(m_Client_Socket);
	closesocket(m_Server_Socket);
		
	g_ProgramEnd = true;

	SetState(FSM_SR_IDLE);
	PrepareNewMessage(0x00, MSG_Set_All);
	SetMsgToAutomate(SR_AUTOMATE_TYPE_ID);
	SetMsgObjectNumberTo(0);
	SendMessage(SR_AUTOMATE_MBX_ID);
}

void SrAuto::FSM_Sr_Last_State(){
	printf("\n******************************************\n");
	printf("****************LAST_STATE****************\n");
	printf("******************************************\n");
}

void SrAuto::NetMsg_2_FSMMsg(const char* apBuffer, uint16 anBufferLength) {
	PrepareNewMessage(0x00, MSG_MSG);
	SetMsgToAutomate(SR_AUTOMATE_TYPE_ID);
	SetMsgObjectNumberTo(0);
	AddParam(PARAM_DATA,anBufferLength,(uint8 *)apBuffer);
	SendMessage(SR_AUTOMATE_MBX_ID);
}


DWORD SrAuto::ServerListener(LPVOID param) {
	SrAuto* pParent = (SrAuto*) param;
	int nReceivedBytes;
	char* buffer = new char[255];

	do {
		nReceivedBytes = recv(pParent->m_Client_Socket, buffer, 255, 0);
		if (nReceivedBytes == 0)
		{
			if (!m_ShuttingDown)
				printf("Server disconnected last state!\n");
			pParent->FSM_Sr_Last_State();
			break;
		}
		if (nReceivedBytes < 0) 
		{
			if (!m_ShuttingDown)
				printf("Server disconnected!\n");
			break;
		}
		pParent->NetMsg_2_FSMMsg(buffer, nReceivedBytes);

		Sleep(1000); 
			
	} while(1);

	delete [] buffer;
	return 1;
}


/* Automat sending message to yourself for starting system */
void SrAuto::Start(){
	PrepareNewMessage(0x00, MSG_Set_All);
	SetMsgToAutomate(SR_AUTOMATE_TYPE_ID);
	SetMsgObjectNumberTo(0);
	SendMessage(SR_AUTOMATE_MBX_ID);
}