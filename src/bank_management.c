#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <limits.h>
#include "bank.h"

struct customer s[100];
char file_enc[] = "../data/user_data_enc.csv";
int size = 0;

static const char *encoded_data_path(void){
    const char *path = getenv("BANK_DATA_FILE");
    return path && path[0] ? path : file_enc;
}

void getFile(){
    FILE* fp = fopen(encoded_data_path(), "r");
    int i=0;
    if (!fp){
        if (errno != ENOENT)
            perror("Could not open account data");
        size = 0;
        return;
    } else {
        char buffer[256];
        int row = 0;
        while (fgets(buffer,256, fp)){
            row++;
            if (row == 1)continue;
            if (i >= 100) {
                fprintf(stderr, "Account limit exceeded.\n");
                break;
            }
            char* value = strtok(buffer, ",");
            int field = 0;
            while (value && field < 10){
                decrypt(value);
                switch (field) {
                    case 0: strcpy(s[i].last_login, value); break;
                    case 1: strcpy(s[i].userName, value); break;
                    case 2: strcpy(s[i].password, value); break;
                    case 3: strcpy(s[i].mob_no, value); break;
                    case 4: strcpy(s[i].accNo, value); break;
                    case 5: strcpy(s[i].IFSCcode, value); break;
                    case 6: s[i].balance = atoi(value); break;
                    case 7: strcpy(s[i].email, value); break;
                    case 8: strcpy(s[i].upiId, value); break;
                    case 9: s[i].upiPass = atoi(value); break;
                }
                field++;
                value = strtok(NULL, ",");
            }
            if (field != 10) {
                fprintf(stderr, "Invalid account record at row %d.\n", row);
                break;
            }
            i++;
        }
        fclose(fp);
    }
    size=i;

}

void putFile(){
    FILE* fp = fopen(encoded_data_path(), "w");
    if (!fp) {
        perror("Could not save account data");
        return;
    }
    int i=0;
    fputs("Logout_time,Username,Password,MobNo,AccountID,IFSC,Balance,Email,UPI_ID,UPI_passcode\n",fp);
    while(i<size)
    {
        encrypt(s[i].last_login);
        fputs(s[i].last_login, fp);
        fputc(',',fp);
        encrypt(s[i].userName);
        fputs(s[i].userName,fp);
        fputc(',',fp);
        encrypt(s[i].password);
        fputs(s[i].password,fp);
        fputc(',',fp);
        encrypt(s[i].mob_no);
        fputs(s[i].mob_no, fp);
        fputc(',', fp);
        encrypt(s[i].accNo);
        fputs(s[i].accNo,fp);
        fputc(',',fp);
        encrypt(s[i].IFSCcode);
        fputs(s[i].IFSCcode,fp);
        fputc(',',fp);
        char text[40], text2[40];
        sprintf(text, "%d", s[i].balance);
        encrypt(text);
        fputs(text,fp);
        fputc(',',fp);
        encrypt(s[i].email);
        fputs(s[i].email,fp);
        fputc(',',fp);
        encrypt(s[i].upiId);
        fputs(s[i].upiId,fp);
        fputc(',',fp);
        sprintf(text2, "%d", s[i].upiPass);
        encrypt(text2);
        fputs(text2,fp);
        fputs("\n",fp);
        i++;
    }
    fclose(fp);
}

void modify_details(int user_index, const char password[40], const char number[11], const char email[50]){
    if (strlen(number) != 0){
        strcpy(s[user_index].mob_no, number);
        char mob_no_t[15];
        strcpy(mob_no_t, s[user_index].mob_no);
        strcat(mob_no_t, "@pesu");
        strcpy(s[user_index].upiId, mob_no_t);
    }
    if (strlen(password)!=0){
        strcpy(s[user_index].password, password);
    }
    if (strlen(email)!=0){
        strcpy(s[user_index].email, email);
    }
}

int get_user_index(const char user[]){
    for(int i=0;i<size;i++){
        if(!strcmp(s[i].userName,user))
            return i;
    }
    return 0;
}

void accGenerator(char *account_number){
    static int seeded = 0;
    int unique;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = 1;
    }
    do {
        char number[17] = "";
        unique = 1;
        for (int i=0;i<16;i++)
            number[i] = (char)('0' + rand()%10);
        for (int i=0;i<size-1;i++) {
            if (strcmp(s[i].accNo, number) == 0) {
                unique = 0;
                break;
            }
        }
        if (unique)
            strcpy(account_number, number);
    } while (!unique);
}

int set_upi_pass(int user_index, const char *pass){
    if (strlen(pass) != 6)
        return 2;
    for (size_t i = 0; pass[i]; ++i) {
        if (pass[i] < '0' || pass[i] > '9')
            return 2;
    }
    int upi_pass = atoi(pass);
    if(upi_pass>=100000 && upi_pass<=999999){
        s[user_index].upiPass = upi_pass;
        return 1;
    } else {
        return 2;
    }
}

static int parse_amount(const char *text, int *amount){
    char *end;
    long parsed;
    if (!text || !text[0])
        return 0;
    errno = 0;
    parsed = strtol(text, &end, 10);
    if (errno || *end != '\0' || parsed <= 0 || parsed > INT_MAX)
        return 0;
    *amount = (int)parsed;
    return 1;
}

int deposit(int user_index, const char *amount){
    int deposit_amount;
    if (!parse_amount(amount, &deposit_amount) ||
        s[user_index].balance > INT_MAX - deposit_amount)
        return 1;
    s[user_index].balance += deposit_amount;
    return 0;
}

int withdraw(int user_index, const char *amount){
    int amount1;
    if (!parse_amount(amount, &amount1) ||
        amount1 > s[user_index].balance)
        return 1;
    s[user_index].balance = s[user_index].balance - amount1;
    return 0;
}

int neft_withdraw(int user_index, const char *amount, const char *acc_id){
    int amount1;
    int receiver = -1;
    if (!parse_amount(amount, &amount1) ||
        amount1 > s[user_index].balance)
        return 2;
    for (int i = 0; i < size; i++){
        if (strcmp(s[i].accNo, acc_id) == 0 && i != user_index) {
            receiver = i;
            break;
        }
    }
    if (receiver == -1){
        return 1;
    }
    if (s[receiver].balance > INT_MAX - amount1)
        return 2;
    s[user_index].balance = s[user_index].balance - amount1;
    s[receiver].balance += amount1;
    return 0;
}
int upi_transfer(int user_index, const char *pass, const char *amount, const char *upi_rec){
    int amount1;
    if (!parse_amount(amount, &amount1))
        return 3;
    if (strlen(pass) != 6)
        return 0;
    for (size_t i = 0; pass[i]; ++i) {
        if (pass[i] < '0' || pass[i] > '9')
            return 0;
    }
    int pass1 = atoi(pass);
    if (s[user_index].upiPass == pass1){
        int receiver = -1;
        for (int i = 0; i < size; i++){
            if (strcmp(s[i].upiId, upi_rec) == 0 && i != user_index) {
                receiver = i;
                break;
            }
        }
        if (receiver == -1)
            return 2;
        if (amount1 > s[user_index].balance ||
            s[receiver].balance > INT_MAX - amount1)
            return 3;
        s[user_index].balance = s[user_index].balance - amount1;
        s[receiver].balance += amount1;
        return 1;
    } else {
        return 0;
    }
}

void signup(const char username[40], const char password[40], const char number[11], const char email[50]){
    if (size >= 100) {
        fprintf(stderr, "Account limit exceeded.\n");
        return;
    }
    size++;
    int i = size-1;
    char mob_no_t[15], buffer[100];
    strcpy(s[i].userName, username);
    strcpy(s[i].password, password);
    strcpy(s[i].mob_no, number);
    strcpy(s[i].email, email);
    strcpy(s[i].IFSCcode, "PESU0002001");
    strcpy(buffer, __TIME__);
    strcat(buffer, "-");
    strcat(buffer, __DATE__);
    strcpy(s[i].last_login, buffer);
    accGenerator(s[i].accNo);
    s[i].balance = 0;
    strcpy(mob_no_t, s[i].mob_no);
    strcat(mob_no_t, "@pesu");
    strcpy(s[i].upiId, mob_no_t);
    s[i].upiPass = 0;
}

int login_checker(const char username[], char pass[]){
    for (int i = 0; i < size; i++){
        if (strcmp(s[i].userName, username) == '0' || strcmp(s[i].userName, username) == 0) {
            char p[50];
            strcpy(p, s[i].password);
            //decrypt(p);
            strcpy(pass, p);
            return 1;
        }
    }
    return 0;
}

int login(const char username[50], const char password[50]){
    char pass[50];
    if (!login_checker(username, pass))
        return 1;
    if (strcmp(pass, password) == '0' || strcmp(pass, password) == 0)
        return 0;
    else {
        return 2;
    }
}

int find_user(const char username[]){
    for (int i = 0; i < size; i++){
        if (strcmp(s[i].userName, username) == '0' || strcmp(s[i].userName, username) == 0) {
            return 1;
        }
    }
    return 0;
}

int pass_check(int user_index, const char pass[40]){
    char password[40];
    strcpy(password, s[user_index].password);
    if (strcmp(password, pass) == '0' || strcmp(password, pass) == 0)
        return 1;
    else
        return 0;
}

void logout_set_time(int user_index){
    char buffer[100];
    strcpy(buffer, __TIME__);
    strcat(buffer, "-");
    strcat(buffer, __DATE__);
    strcpy(s[user_index].last_login, buffer);
}