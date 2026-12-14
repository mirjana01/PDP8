#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

//brojaci
int b; //brojac koji mi sluzi da znam kada da sacuvam pocetnu adresu programa
int pocetnaAdresaPrograma;
int brojac_za_podatke;
int podaci_pocetak;

//memorija i registri
int RAM[4096][16];

int PC[12];
int I, OPR[3], MAR[12];
int MBR[16];
int AC[16];
int E;
int SC[2];
int S;
int F, R;

int tact[4];
int cycle[4];
int q[8];

//pomocne funkcije
void Decoder2x4(int x[2], int e, int y[4]) {
    y[0] = !x[0] && !x[1] && e;
    y[1] = !x[0] && x[1] && e;
    y[2] = x[0] && !x[1] && e;
    y[3] = x[0] && x[1] && e;

}

void Decoder3x8(int x[3], int e, int y[8]){

    y[0] = !x[0] && !x[1] && !x[2] && e;
    y[1] = !x[0] && !x[1] &&  x[2] && e;
    y[2] = !x[0] &&  x[1] && !x[2] && e;
    y[3] = !x[0] &&  x[1] &&  x[2] && e;
    y[4] =  x[0] && !x[1] && !x[2] && e;
    y[5] =  x[0] && !x[1] &&  x[2] && e;
    y[6] =  x[0] &&  x[1] && !x[2] && e;
    y[7] =  x[0] &&  x[1] &&  x[2] && e;


}

int XOR(int x, int y){

   if(x == 1 && y == 1) {
        return 0;
   }
   if(x == 0 && y == 0){
        return 0;
   } else {
        return 1;
   }

}

void increase(int reg[], int n){ //povecava registar za 1, uradjeno pomocu potpunog sabiraca

  int q = 1;  //drugi sabirak
  int p = 0; //prenos
  int i = n - 1; //brojac

  while(i >= 0){
  reg[i] = XOR(XOR(reg[i], q), p);
  p = (XOR(reg[i], q) && p) || (reg[i]&&q);
  i--;
  }
}

void clearRegister(int reg[], int numOfBits){

for(int i = 0; i < numOfBits; i++){
    reg[i] = 0;
}

}


int convertToDecimal(int arr[], int l)
{//pretvara binarni niz u broj(dekadno)
    int n = 0;
    int i;

    for (i = 0; i < l; ++i) {
        n <<= 1;
        n += arr[i];
    }

    return n; //vraca integer
}


//pomocne fje za memoriju
void copyToMemory12Bits(int adress, int *source){ //kopira 12bitne registre u memoriju

    for(int i = 11; i >= 0; i--){//s desna na lijevo kopiram registar u memoriju
        RAM[adress][i + 4] = source[i];
    }
    for(int i = 0; i < 4; i++){ //prva 4 bita postaju 0
        RAM[adress][i] = 0;
    }

}

void copyToMemory(int adress, int *source){ //kopira 16bitne registre u memoriju

   for(int i = 0; i < 16; i++){
    RAM[adress][i] = source[i];
    }

}

void readMemory(int adress, int *destination){ //cita iz memorije sa adrese adress i stavlja u niz destination

for(int i = 0; i < 16; i++){
    destination[i] = RAM[adress][i];
}


}

void printMemoryWord(int adress){//stampa memorijsku rijec sa adrese adress

   for(int i = 0; i < 16; i++){
    printf("%d ", RAM[adress][i]);
   }

}

void copyBits(int to[], int from[], int numOfBits){//kopira iz jednog registra u drugi, radi samo ako je broj bita isti

  for(int i = 0; i < numOfBits; i++){
    to[i] = from[i];
  }

}

void printRegisters(int *a, int n) { //stampa registre
    for(int i=0;i<n;i++)
        printf("%d ", a[i]);

    printf("\n");
}

//pomocne za stringove
int searchString(char * str, char * str_1){//detektuje str_1 u stringu str, ako ima vraca 1, ako ne vraca 0

    char *ptr = strstr(str, str_1);
    if(ptr == NULL){
     return 0;
    }else{
     return 1;
    }


}

int isEmpty(char *string){ //provjerava je li str prazan, vraca 0 ako nije, 1 ako jeste
   int d = 1;
   for(int i = 0; i < strlen(string); i++){
    if(!iswspace(string[i])){
        d = 0;
    }
   }
   return d;
}

int detectEmpty(int reg[], int n){//vraca 1 ako je registar prazan
   int d = 1;
   for(int i = 0; i < n; i++){
    if(reg[i] == 1){
        d = 0;
    }
   }

   return d;
}

void sabiranjeACSaPrenosom(int *arr_1){
   int empty_arr[16];
   for(int i = 0; i < 16; i++){
    empty_arr[i] = 0;
   }

   int carry = 0;

   for(int i = 15; i >= 0; i--){
    if(arr_1[i] == 1){
        if(AC[i] == 1){
            if(carry){
                empty_arr[i] = 1;
            }else{
                empty_arr[i] = 0;
                carry = 1;
            }
        }else{
           if(carry){
            empty_arr[i] = 0;
           } else{
             empty_arr[i] = 1;
           }
        }
    } else{
       if(AC[i] == 1){
        if(carry){
            empty_arr[i] = 0;
        }else {
            empty_arr[i] = 1;
        }
       }else{
          if (carry == 1) {
					empty_arr[i] = 1;
					carry = 0;
				}
				else {
					empty_arr[i] = 0;
				}
       }

    }
   }

   for(int i = 0; i < 16; i++){
    AC[i] = empty_arr[i];
   }
   E = carry;

}

//funkcije koje sluze za ucitavanje iz fajla u memoriju
void decodeInst(char * inst, int arr[]){
//prepoznaje instrukciju i odgovarajuce bite upisuje u niz koji se salje u memoriju

  if(searchString(inst, "LDA")){
    arr[1] = 0;
    arr[2] = 1;
    arr[3] = 0;
  }
  else if(searchString(inst, "STA")){
    arr[1] = 0;
    arr[2] = 1;
    arr[3] = 1;
  }
  else if(searchString(inst, "AND")){
    arr[1] = 0;
    arr[2] = 0;
    arr[3] = 0;
  }
  else if(searchString(inst, "ADD")){
    arr[1] = 0;
    arr[2] = 0;
    arr[3] = 1;
  }
  else if(searchString(inst, "BUN")){
    arr[1] = 1;
    arr[2] = 0;
    arr[3] = 0;
  }
  else if(searchString(inst, "BSA")){
    arr[1] = 1;
    arr[2] = 0;
    arr[3] = 1;
  }
  else if(searchString(inst, "ISZ")){
    arr[1] = 1;
    arr[2] = 1;
    arr[3] = 0;
  }
  else{// 111
    arr[1] = 1;
    arr[2] = 1;
    arr[3] = 1;
  }


}


void registerInstructionToMemory(int *arr, char *inst){ //setuje 12bitni dio registarske instrukcije

   if(searchString(inst, "CLA")){
    arr[0] = 1;
   }
   if(searchString(inst, "CLE")){
    arr[1] = 1;
   }
   if(searchString(inst, "CMA")){
    arr[2] = 1;
   }
   if(searchString(inst, "CME")){
    arr[3] = 1;
   }
   if(searchString(inst, "CIR")){
    arr[4] = 1;
   }
   if(searchString(inst, "CIL")){
    arr[5] = 1;
   }
   if(searchString(inst, "INC")){
    arr[6] = 1;
   }
   if(searchString(inst, "SPA")){
    arr[7] = 1;
   }
   if(searchString(inst, "SNA")){
    arr[8] = 1;
   }
   if(searchString(inst, "SZA")){
    arr[9] = 1;
   }
   if(searchString(inst, "SZE")){
    arr[10] = 1;
   }
   if(searchString(inst, "HLT")){
    arr[11] = 1;
   }

}


//loader:
void parse(int memoryAdress, char *a, int adress, int binary_adress[], char * instruction){

   //binary_adress je drugi dio naredbe
  if(searchString(instruction, "DEC") == 1){ //podatak
        //moras da imas dio ako je negativan, ovo je ako je pozitivan

   if(brojac_za_podatke == 0){//sacuvaj pocetnu adresu podataka
    podaci_pocetak = memoryAdress;
   }
   brojac_za_podatke++;


    if(strstr(a, "-")){//slucaj kada je podatak negativan broj
        a += 1; //eliminisem minus i pretvorim pozitivni dio broja u binarni niz
        //printf("%s", a);
        adress = atoi(a);
        //printf("%d", adress);

        int l = 15;
        while(adress > 0){
           binary_adress[l] = adress%2;
           adress = adress / 2;
           l--;
        }

        for(int s = 0; s < 16; s++){//komplementiram
            binary_adress[s] = !binary_adress[s];
        }
        increase(binary_adress, 16);//dodam 1 (drugi komplement)

    }


    copyToMemory(memoryAdress, binary_adress);
    printMemoryWord(memoryAdress);
    printf( " ----> RAM[%d] ", memoryAdress);
    printf("\n");
    printf("\n");


  } else{


      if(adress == 0){//registarska naredba, nema drugog dijela naredbe
        binary_adress[0] = 0;
        binary_adress[1] = 1;
        binary_adress[2] = 1;
        binary_adress[3] = 1;

        registerInstructionToMemory(binary_adress+4, instruction); //u niz binary_adress upisuje odgovarajucu naredbu

        copyToMemory(memoryAdress, binary_adress);

        printMemoryWord(memoryAdress);
        printf( " ----> RAM[%d] ", memoryAdress);
        printf("\n");
        printf("\n");
    }

    else{ //memorijska naredba
    if(searchString(instruction, "*") == 1){//direktno ili indirektno adresiranje, 1. bit naredbe
     binary_adress[0] = 1;
    } else{
     binary_adress[0] = 0;
    }

    decodeInst(instruction, binary_adress);//3 bita koja govore koja je naredba, ostatak naredbe je adresa argumenta ili adresa adrese argumenta
    copyToMemory(memoryAdress, binary_adress);

    printMemoryWord(memoryAdress);
    printf( " ----> RAM[%d] ", memoryAdress);
    printf("\n");
    printf("\n");

  }

}
}

//pomocne funkcije za execute ciklus:

void cirEAC(){//desni shift AC

  int x = AC[15];

  for(int i = 15; i > 0; i--){
    AC[i] = AC[i - 1];
  }

  AC[0] = E;
  E = x;

}

void cilEAC(){//lijevi shift AC

  int x = AC[0];

  for(int i = 0; i < 15; i++){
    AC[i] = AC[i+1];
  }

  AC[15] = E;
  E = x;

}

void registerInstructionExecute(int * instruction_arr){//registarske instrukcije
   //u toku execute ciklusa se 5-16 dio MBR prepise u MAR
   if(instruction_arr[0] == 1){ //CLA
    printf("0 --> AC : ");
    printf("AC : ");
    printRegisters(AC, 16);
     for(int i = 0; i < 16; i++){
        AC[i] = 0;
     }
    printf("AC : ");
    printRegisters(AC, 16);
   }
   if(instruction_arr[1] == 1){ //CLE
    printf("E <-- 0");
    printf("E: %d\n", E);
    E = 0;
    printf("E: %d\n", E);
   }
   if(instruction_arr[2] == 1){//CMA
     printf("AC <-- !AC \n");

     printf("AC : ");
     printRegisters(AC, 16);

     for(int i = 0; i < 16; i++){
        if(AC[i] == 0){
            AC[i] = 1;
        } else{
            AC[i] = 0;
        }
     }

     printf("!AC : ");
     printRegisters(AC, 16);

   }
   if(instruction_arr[3] == 1){//CME
    printf("E <-- !E\n");
    printf("E: %d\n", E);

    if(E = 1){
        E = 0;
    }
    if(E = 0){
        E = 1;
    }

    printf("!E: %d\n", E);

   }
   if(instruction_arr[4] == 1){//CIR
     printf("E : %d  AC : ", E);
     printRegisters(AC, 16);
     cirEAC();
     printf("cirEAC \n");
     printf("E : %d  AC : ", E);
     printRegisters(AC, 16);
   }
   if(instruction_arr[5] == 1){//CIL
     printf("E : %d  AC : ", E);
     printRegisters(AC, 16);
     cilEAC();
     printf("cilEAC \n");
     printf("E : %d  AC : ", E);
     printRegisters(AC, 16);
   }
   if(instruction_arr[6] == 1){//INC
    int jedan[16]; // niz 0, 0, ....., 1 sabira sa AC i cuva prenos u E
    for(int i = 0; i < 15; i++){
        jedan[i] = 0;
    }
    jedan[15] = 1;
    printRegisters(jedan, 16);
    printRegisters(AC, 16);
    printf("AC + 1: ");
    sabiranjeACSaPrenosom(jedan);
    printRegisters(AC, 16);
   }
   if(instruction_arr[7] == 1){//SPA
        printf("SPA\n");
        printf("AC : ");
        printRegisters(AC, 16);

        printf("PC : ");
        printRegisters(PC, 12);

    if(AC[0] == 0){
        increase(PC, 12);
        printf("PC+1: ");
        printRegisters(PC, 12);
    }
   }
   if(instruction_arr[8] == 1){//SNA
       printf("SNA\n");
       printf("AC : ");
       printRegisters(AC, 16);

       printf("PC : ");
       printRegisters(PC, 12);

    if(AC[0] == 1){
        increase(PC, 12);
        printf("PC+1: ");
        printRegisters(PC, 12);
    }
   }
   if(instruction_arr[9] == 1){//SZA
      printf("SZA\n");
      printf("AC : ");
      printRegisters(AC, 16);

      printf("PC : ");
      printRegisters(PC, 12);

    if(detectEmpty(AC, 16)){
        increase(PC, 12);
        printf("PC+1: ");
        printRegisters(PC, 12);
    }
   }
   if(instruction_arr[10] == 1){//SZE
    printf(" E : %d", E);
    printf("PC: ");
    printRegisters(PC, 12);
    if(E == 0){
        increase(PC, 12);
        printf("PC+1: ");
        printRegisters(PC, 12);
    }
   }
   if(instruction_arr[11] == 1){//HLT
    S = 0;

    printf(" HLT : ");
    printf("%d --> S\n", S);
   }


}

void memoryInstruction(){ //memorijske instrukcije

   if(q[0] == 1){//AND

    int newArr[16];
    for(int i = 0; i < 16; i++){
        newArr[i] = MBR[i] && AC[i];
    }

    printf("AC: ");
    printRegisters(AC, 16);
    printf("MBR (RAM[MAR]): ");
    printRegisters(MBR, 16);
    printf("AC ^ MBR: ");
    printRegisters(newArr, 16);

    for(int i = 0; i < 16; i++){
        AC[i] = newArr[i];
    }

    printf("AC ^ MBR --> AC \n");
    printf("AC: ");
    printRegisters(AC, 16);

   }

   if(q[1] == 1){//ADD
     printf("AC + MBR(RAM[MAR]) --> AC \n");
     printf("AC: ");
     printRegisters(AC, 16);

     printf("MBR (RAM[MAR]): ");
     printRegisters(MBR, 16);


     sabiranjeACSaPrenosom(MBR);

     printf("AC + MBR: ");
     printRegisters(AC, 16);

     printf("E (prenos) : %d\n", E);


   }

   if(q[2] == 1){//LDA - iz memorije u akumulator

    copyBits(AC, MBR, 16);

   printf("MBR (RAM[MAR]) --> AC : ");
   printRegisters(MBR, 16);
   printf(" --> ");
   printRegisters(AC, 16);

   }

   if(q[3] == 1){//STA - iz akumulatora u memoriju
       //lokacija je efektivna adresa(MAR), u prvom taktu execute ciklusa je drugi dio naredbe iz MBR prepisan u MAR
    int adress = convertToDecimal(MAR, 12);
    copyToMemory(adress, AC);

    printf(" AC  -->  RAM[%d] : ", adress);
    printRegisters(AC, 16);
    printf(" --> ");
    printMemoryWord(adress);
    printf("\n");

   }
   if(q[4] == 1){//BUN
    printf("MAR --> PC : \n");
    copyBits(PC, MAR, 12);

    printRegisters(MAR, 12);
    printf(" --> ");
    printRegisters(PC, 12);

   }
   if(q[5] == 1){//BSA
    int adress = convertToDecimal(MAR, 12);
    printf("PC --> RAM[%d] : ", adress);

    copyToMemory12Bits(adress, PC);
    printRegisters(PC, 12);
    printf(" --> ");
    printMemoryWord(adress);

    printf("MAR+1 --> PC : "); //druga mogucnost increase(PC, 12)

    printf("MAR: ");
    printRegisters(MAR, 12);

    increase(MAR, 12);

    printf("MAR+1 : ");
    printRegisters(MAR, 12);

    printf("MAR --> PC : ");
    copyBits(PC, MAR, 12);

    printRegisters(MAR, 12);
    printf(" --> ");
    printRegisters(PC, 12);
   }
   if(q[6] == 1){//ISZ
    //moze i sa MBR ovdje, tu je argument
    int adress = convertToDecimal(MAR, 12);
    int locationContent[16];

    readMemory(adress, locationContent);

    printf("RAM[%d] : ", adress);
    printRegisters(locationContent, 16);

    increase(locationContent, 16);

    printf("RAM[%d] + 1 : ", adress);
    printRegisters(locationContent, 16);

    copyToMemory(adress, locationContent);
     printf("RAM[%d] + 1 --> RAM[%d] : ", adress, adress);
     printRegisters(locationContent, 16);
     printf(" --> ");
     printMemoryWord(adress);

     printRegisters(PC, 12);

    if(detectEmpty(locationContent, 16) == 1){
        increase(PC, 12);
        printf("PC+1: ");
        printRegisters(PC, 12);
    }
   }

}


//ciklusi :
void fetch(){

   if(tact[0] == 1){// iz PC u MAR
    copyBits(MAR, PC, 12);

    printf("PC --> MAR: ");
    printRegisters(PC, 12);
    printf(" --> ");
    printRegisters(MAR, 12);
    printf("\n");

    tactGenerator();
   }
   if(tact[1] == 1){ //iz memorije u MBR
    int adress = convertToDecimal(MAR, 12);

    copyBits(MBR, RAM[adress], 16);//citamo memor rijec i stavljamo u bafer

    printf("RAM[%d]  --> MBR\n", adress);
    printMemoryWord(adress);
    printf(" --> ");
    printRegisters(MBR, 16);

    printf("PC+1 ");
    printRegisters(PC, 12);
    increase(PC, 12);
    printRegisters(PC, 12);

    tactGenerator();
   }
   if(tact[2] == 1){ //prepisi iz MBR u I i OPR
    I = MBR[0];
    printf("MBR --> I\n");
    for(int i = 1; i < 4; i++){ // MBR(2-4) ---> OPR
        OPR[i - 1] = MBR[i];
    }
    printf("MBR(2-4) ---> OPR\n");
    tactGenerator();
   }
   if(tact[3] == 1){
    //podessava vrijednosti F i R
    if((q[7] != 1) && I == 1){ //indirect, ako je memorijska naredba sa indirektnim adresiranjem
            R = 1;
        }else { //execute, u svim ostalim slucajevima
            F = 1;
        }
    printf("F: %d R: %d\n", F, R);
    tactGenerator();
   }

}

void indirect() {

   if(tact[0] == 1){
    printf("MBR(4-16) --> MAR :");
    copyBits(MAR, MBR+4, 12);
    printRegisters(MBR+4, 12);
    printf(" --> ");
    printRegisters(MAR, 12);
    tactGenerator();
   }
   if(tact[1] == 1){
    int adress = convertToDecimal(MAR, 12);
    readMemory(adress, MBR);//cita adresu argumenta
    printf("RAM[%d] --> MBR :", adress);
    printMemoryWord(adress);
    printf(" --> ");
    printRegisters(MBR, 16);
    tactGenerator();
   }
   if(tact[2] == 1){
    printf("...\n");
    tactGenerator();
   }
   if(tact[3] == 1){
    F = 1;
    R = 0;
    printf("F: %d R: %d\n", F, R);
    tactGenerator();
   }

}

void execute(){

   if((q[7] == 1) && I == 0){//registarska naredba
    if((tact[0] == 1) || (tact[1] == 1) || (tact[2] == 1)){
        printf("...\n");
        tactGenerator();
    }
    if(tact[3] == 1){
        registerInstructionExecute(MBR+4);
        F = 0;
        printf("F: %d R: %d\n", F, R);
        tactGenerator();
    }
   } else {//memorijska naredba
      if(tact[0] == 1){//donosi se adresa argumenta u MAR
        copyBits(MAR, MBR+4, 12);

        printf("MBR+4 --> MAR: ");
        printRegisters(MBR+4, 12);
        printf(" --> ");
        printRegisters(MAR, 12);
        printf("\n");

        tactGenerator();
     }
     if(tact[1] == 1){//cita se argument
      int adress = convertToDecimal(MAR, 12); //adresu pretvara u dekadno

      printf("RAM[%d] --> MBR: ", adress);
      printMemoryWord(adress);
      printf(" --> ");

      readMemory(adress, MBR);//citamo memor rijec i stavljamo u bafer

      printRegisters(MBR, 16);
      printf("\n");
      tactGenerator();
   }
   if(tact[2] == 1){
    memoryInstruction();
    tactGenerator();
   }
   if(tact[3] == 1){
    F = 0;
    printf("F: %d R: %d\n", F, R);
    tactGenerator();
   }
   }



}

//generator taktova:

void tactGenerator(){

    Decoder2x4(SC, S, tact);
    printf("\n");
    printf("tact:   ");
    printRegisters(tact, 4);
    printf("\n");
    increase(SC, 2);

    int FR[2] = {F, R};
    Decoder2x4(FR, 1, cycle);
    printf("cycle:  ");
    printRegisters(cycle, 4);
    printf("\n");

    Decoder3x8(OPR, 1, q);
    printf("q0 - q7: ");
    printRegisters(q, 8);
    printf("\n");

    if(cycle[0] == 1){ //provjeravam niz cycle i idem u odgovarajuci ciklus
        fetch();
    }
     if(cycle[1] == 1){
       indirect();
    }
    if(cycle[2] == 1){
        execute();
    }

}


void run(){

   S = 1;
   tactGenerator();

}

int main()
{
   FILE * p = fopen("program_4.txt", "r+");

    printf("Loading: \n");
    if(p == NULL){
        printf("Nemoguce otvoriti fajl");
    }

    do{ //svaku instrukciju dijeli i salje funkciji parse

        char instruction[200];
        fgets(instruction, 200, p);

        char * memoryAdress = strtok(instruction, " ");
        char * inst = strtok(NULL, " ");
        char * a = strtok(NULL, "\n");


        int m_adress_dec = atoi(memoryAdress); //memorijska adresa (dekadni zapis)

        int adress = atoi(a); //ostatak naredbe

        printf("%d %s %d\n", m_adress_dec, inst, adress);



        if(m_adress_dec != 0){//ako nije prazan red
        int x = m_adress_dec;

        if(b == 0){//sacuvaj pocetnu adresu u PC i sacuvaj pocetnu memorijsku adresu u dec zapisu
        pocetnaAdresaPrograma = m_adress_dec; //cuvam pocetnu adresu u dekadnom obliku, zbog stampanja memorije
        int adress_array[12]; //cuva binarni zapis memorijske adrese

         for(int i = 0; i < 12; i++){//inicijalizujem niz nulama
           adress_array[i] = 0;
        }

        int l = 11;
        while(x > 0){
           adress_array[l] = x%2;
           x = x / 2;
           l--;
        }

        copyBits(PC, adress_array, 12);//saljem binarni zapis u PC, da bi od te adrese pocelo izvrasavanje programa

        }
        b++;


        int binary_adress_array[16];//cuva drugi dio naredbe

        for(int i = 0; i < 16; i++){
           binary_adress_array[i] = 0;
        }
        int add = adress; //sacuvas drugi dio naredbe jer postaje nula

        if(adress != 0){//ako drugi dio naredbe nije nula, cuva se u niz i predaje funkciji parse

        int l = 15;
        while(add > 0){
           binary_adress_array[l] = add%2;
           add = add / 2;
           l--;
        }

        }


        parse(m_adress_dec, a, adress, binary_adress_array, inst);//a predajem zbog toga sto podatak moze biti i negativan broj

        }
    } while(!feof(p));

    printf("\n");
    printf("Izvrsavanje programa: \n");
    run();

    printf("Stanje registara : \n");

     //stampanje registara
     printf("\n I:  %d", I);

    printf("\n OPR:");
    printRegisters(OPR, 3);

    printf("\n MAR: ");
    printRegisters(MAR, 12);

    printf("\n PC: ");
    printRegisters(PC, 12);

    printf("\n E : %d   AC: ", E);
    printRegisters(AC, 16);

    printf("\n MBR: ");
    printRegisters(MBR, 16);



    printf("\nF: %d ", F);
    printf("R: %d ", R);


    printf("\n q: ");
    for(int i = 0; i < 8; i++){
        printf("%d ", q[i]);
    }

    printf("\n");

    printf("\nStanje memorije : \n");

    for(int k = pocetnaAdresaPrograma; k < pocetnaAdresaPrograma + b - brojac_za_podatke; k++){
        printf("%d :" , k);
        printMemoryWord(k);
        printf("\n");
     }

     printf("\n");

     for(int l = podaci_pocetak; l <= podaci_pocetak + brojac_za_podatke; l++){
         printf("%d :" , l);
        printMemoryWord(l);
        printf("\n");
     }



    fclose(p);

    return 0;
}
