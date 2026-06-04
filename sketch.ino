// =================================================================================
//  Sistema de monitoramento de ambiente para fabricação de peças em missão espacial
//  BMP180 + RTC + EEPROM + LCD I2C
//  Menu: idioma (PT/EN) + unidade de temperatura (C/F)
//  Liga/desliga: pressão longa (2s) no botão vermelho
//  LEDs: verde = liberado, amarelo = aviso, vermelho = bloqueado
//  Desenvolvido por AsiaDev
// =================================================================================
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <Wire.h>
#include <EEPROM.h>
#include <avr/pgmspace.h>
#include <Adafruit_BMP085.h>

// CONFIGURAÇÕES GERAIS
#define SERIAL_OPTION 1
#define LOG_OPTION    0
#define UTC_OFFSET    -3
#define EEPROM_ESTOQUE 1016

// BMP180
Adafruit_BMP085 bmp;

// LCD
LiquidCrystal_I2C lcd(0x27, 16, 2);

// RTC
RTC_DS1307 RTC;

// EEPROM
const int maxRecords = 100;
const int recordSize = 8;
int currentAddress   = 0;
const int endAddress = maxRecords * recordSize;
#define EEPROM_IDIOMA  1020
#define EEPROM_UNIDADE 1021
#define EEPROM_MAGIC   1022
#define MAGIC_VALUE    0xAB

// PINOS
const int led_vermelho  = 7;
const int led_amarelo   = 8;
const int led_verde     = 9;
const int buzzer        = 6;
const int btn_desligar  = 3;
const int btn_proximo   = 4;
const int btn_confirmar = 5;

// PARÂMETROS DE FUNCIONAMENTO
float trigger_t_min = -140.0;
float trigger_t_max = 140.0;
float trigger_p_min = 6.0;
float trigger_p_max = 1050.0;

// MARGENS DE AVISO
#define MARGEM_TEMP  50.0
#define MARGEM_PRESS 20.0

// CONFIGURAÇÕES DO USUÁRIO
uint8_t cfgIdioma  = 0;
uint8_t cfgUnidade = 0;

// LIGA/DESLIGA
bool sistemaLigado = true;
#define TEMPO_LONG_PRESS 2000UL

// STRINGS EM PROGMEM
unsigned long ultimaLeitura = 0;
const unsigned long INTERVALO_LEITURA = 30000; // 30 segundos
uint8_t peca_selecionada = 0;
int estoque_filamento = 100;

const char* nomes_pecas_pt[] = {
  "Coifa",
  "Suporte",
  "Tubeira",
  "Tanque",
  "Engrenagem"
};

const char* nomes_pecas_en[] = {
  "Shroud",
  "Bracket",
  "Nozzle",
  "Tank",
  "Gear"
};

const char pt_escolha[]      PROGMEM = "Escolha peca";
const char pt_selecionado[]  PROGMEM = "Selecionado:";
const char pt_impbloq1[]     PROGMEM = "IMPRESSAO";
const char pt_impbloq2[]     PROGMEM = "BLOQUEADA";
const char pt_semfil[]       PROGMEM = "Sem filamento!";
const char pt_fabricando1[]  PROGMEM = "Fabricacao em";
const char pt_fabricando2[]  PROGMEM = "andamento...";
const char pt_concluida[]    PROGMEM = "Peca concluida!";
const char pt_estoque1[]     PROGMEM = "Estoque restante";
const char pt_estoque2[]     PROGMEM = "Filamento:";
const char pt_fabricar1[]    PROGMEM = "Pressione OK";
const char pt_fabricar2[]    PROGMEM = "para fabricar";
const char pt_reabastecer[]  PROGMEM = "Reabastecer";
const char pt_bemvindo[]    PROGMEM = "Bem-vindo!";
const char pt_iniciando[]   PROGMEM = "Iniciando...";
const char pt_cuidado[]     PROGMEM = "CUIDADO!";
const char pt_bloqueado[]   PROGMEM = "BLOQUEADO!";
const char pt_liberado[]    PROGMEM = "Liberado para";
const char pt_imprimir[]    PROGMEM = "imprimir!";
const char pt_temperatura[] PROGMEM = "Temp";
const char pt_pressao[]     PROGMEM = "Pressao";
const char pt_fora[]        PROGMEM = " fora!";
const char pt_celsius[]     PROGMEM = "Celsius";
const char pt_fahrenheit[]  PROGMEM = "Fahrenheit";
const char pt_unidade[]     PROGMEM = "Unidade temp:";
const char pt_salvo[]       PROGMEM = "Config. salva!";
const char pt_carregado[]   PROGMEM = "Config. carregada";
const char pt_padrao[]      PROGMEM = "Padrao: PT + C";
const char pt_desligando[]  PROGMEM = "Desligando...";
const char pt_ligando[]     PROGMEM = "Ligando...";


const char en_escolha[]      PROGMEM = "Choose part";
const char en_selecionado[]  PROGMEM = "Selected:";
const char en_impbloq1[]     PROGMEM = "PRINTING";
const char en_impbloq2[]     PROGMEM = "BLOCKED";
const char en_semfil[]       PROGMEM = "No filament!";
const char en_fabricando1[]  PROGMEM = "Printing in";
const char en_fabricando2[]  PROGMEM = "progress...";
const char en_concluida[]    PROGMEM = "Part finished!";
const char en_estoque1[]     PROGMEM = "Remaining stock";
const char en_estoque2[]     PROGMEM = "Filament:";
const char en_fabricar1[]    PROGMEM = "Press OK";
const char en_fabricar2[]    PROGMEM = "to print";
const char en_reabastecer[]  PROGMEM = "Refill";
const char en_bemvindo[]    PROGMEM = "Welcome!";
const char en_iniciando[]   PROGMEM = "Starting...";
const char en_cuidado[]     PROGMEM = "WARNING!";
const char en_bloqueado[]   PROGMEM = "BLOCKED!";
const char en_liberado[]    PROGMEM = "Cleared to";
const char en_imprimir[]    PROGMEM = "print!";
const char en_temperatura[] PROGMEM = "Temp";
const char en_pressao[]     PROGMEM = "Pressure";
const char en_fora[]        PROGMEM = " out!";
const char en_celsius[]     PROGMEM = "Celsius";
const char en_fahrenheit[]  PROGMEM = "Fahrenheit";
const char en_unidade[]     PROGMEM = "Temp unit:";
const char en_salvo[]       PROGMEM = "Config. saved!";
const char en_carregado[]   PROGMEM = "Config. loaded";
const char en_padrao[]      PROGMEM = "Default: PT + C";
const char en_desligando[]  PROGMEM = "Turning off...";
const char en_ligando[]     PROGMEM = "Turning on...";

const char* const str_escolha[]     PROGMEM = { pt_escolha,     en_escolha };
const char* const str_selecionado[] PROGMEM = { pt_selecionado, en_selecionado };
const char* const str_impbloq1[]    PROGMEM = { pt_impbloq1,    en_impbloq1 };
const char* const str_impbloq2[]    PROGMEM = { pt_impbloq2,    en_impbloq2 };
const char* const str_semfil[]      PROGMEM = { pt_semfil,      en_semfil };
const char* const str_fabricando1[] PROGMEM = { pt_fabricando1, en_fabricando1 };
const char* const str_fabricando2[] PROGMEM = { pt_fabricando2, en_fabricando2 };
const char* const str_concluida[]   PROGMEM = { pt_concluida,   en_concluida };
const char* const str_estoque1[]    PROGMEM = { pt_estoque1,    en_estoque1 };
const char* const str_estoque2[]    PROGMEM = { pt_estoque2,    en_estoque2 };
const char* const str_fabricar1[]   PROGMEM = { pt_fabricar1,   en_fabricar1 };
const char* const str_fabricar2[]   PROGMEM = { pt_fabricar2,   en_fabricar2 };
const char* const str_reabastecer[] PROGMEM = { pt_reabastecer, en_reabastecer };

const char* const str_bemvindo[]    PROGMEM = { pt_bemvindo,    en_bemvindo    };
const char* const str_iniciando[]   PROGMEM = { pt_iniciando,   en_iniciando   };
const char* const str_cuidado[]     PROGMEM = { pt_cuidado,     en_cuidado     };
const char* const str_bloqueado[]   PROGMEM = { pt_bloqueado,   en_bloqueado   };
const char* const str_liberado[]    PROGMEM = { pt_liberado,    en_liberado    };
const char* const str_imprimir[]    PROGMEM = { pt_imprimir,    en_imprimir    };
const char* const str_temperatura[] PROGMEM = { pt_temperatura, en_temperatura };
const char* const str_pressao[]     PROGMEM = { pt_pressao,     en_pressao     };
const char* const str_fora[]        PROGMEM = { pt_fora,        en_fora        };
const char* const str_celsius[]     PROGMEM = { pt_celsius,     en_celsius     };
const char* const str_fahrenheit[]  PROGMEM = { pt_fahrenheit,  en_fahrenheit  };
const char* const str_unidade[]     PROGMEM = { pt_unidade,     en_unidade     };
const char* const str_salvo[]       PROGMEM = { pt_salvo,       en_salvo       };
const char* const str_carregado[]   PROGMEM = { pt_carregado,   en_carregado   };
const char* const str_padrao[]      PROGMEM = { pt_padrao,      en_padrao      };
const char* const str_desligando[]  PROGMEM = { pt_desligando,  en_desligando  };
const char* const str_ligando[]     PROGMEM = { pt_ligando,     en_ligando     };

const char nome_pt[] PROGMEM = "Portugues";
const char nome_en[] PROGMEM = "English";
const char* const nomes_idioma[] PROGMEM = { nome_pt, nome_en };

char strBuf[17];
const char* getStr(const char* const* table) {
  strcpy_P(strBuf, (char*)pgm_read_word(&table[cfgIdioma]));
  return strBuf;
}

// ESTADO DO SISTEMA
int estadoGeral      = -1;
int lastLoggedMinute = -1;

bool alertaTemperatura = false;
bool alertaPressao     = false;
bool avisoTemperatura  = false;
bool avisoPressao      = false;
float ultimaTemp       = 0;
float ultimaPressao    = 0;

unsigned long tempoPiscar   = 0;
bool estadoPiscar           = false;
unsigned long tempoAlternar = 0;
bool mostrandoTemp          = true;

// CARACTERES CUSTOMIZADOS
byte sorriso[] = { B00000, B00000, B00000, B11011, B00000, B10001, B01110, B00000 };
byte grau[]    = { B01110, B01010, B01110, B00000, B00000, B00000, B00000, B00000 };
byte seta[]    = { B00100, B01110, B11111, B00100, B00100, B00100, B00100, B00000 };
byte sinalPositivo[8] = { B00000, B00001, B00011, B10110, B11100, B01000, B00000, B00000 };
// PLANETA SATURNO
byte sat1[8] = { B00000, B00000, B00000, B00000, B00000, B00000, B01111, B10000 };
byte sat2[8] = { B00000, B00000, B00111, B01111, B11111, B11111, B11111, B11111 };
byte sat3[8] = { B00000, B00000, B11100, B11110, B11111, B11111, B11111, B11111 };
byte sat4[8] = { B00000, B00000, B00000, B00000, B00000, B00000, B11110, B00001 };
byte sat5[8] = { B10000, B01111, B00000, B00000, B00000, B00000, B00000, B00000 }; 
byte sat6[8] = { B11111, B00000, B11111, B11111, B01111, B00111, B00000, B00000 }; 
byte sat7[8] = { B11111, B00000, B11111, B11111, B11110, B11100, B00000, B00000 }; 
byte sat8[8] = { B00001, B11110, B00000, B00000, B00000, B00000, B00000, B00000 }; 

// ============================================================
//  HELPERS
// ============================================================
bool btnPress(int pino) {
  if (digitalRead(pino) == LOW) {
    delay(50);
    if (digitalRead(pino) == LOW) {
      while (digitalRead(pino) == LOW);
      return true;}}
  return false;
}

bool btnLongPress() {
  static unsigned long tempoInicio = 0;
  static bool esperando = false;
  if (digitalRead(btn_desligar) == LOW) {
    if (!esperando) {
      esperando = true;
      tempoInicio = millis();}
    else if (millis() - tempoInicio >= TEMPO_LONG_PRESS) {
      esperando = false;
      while (digitalRead(btn_desligar) == LOW);
      return true;}
  }
  else {
    esperando = false;
  }
  return false;
}

float toDisplay(float celsius) {
  return cfgUnidade == 1 ? (celsius * 9.0 / 5.0) + 32.0 : celsius;
}

String unidadeStr() { return cfgUnidade == 1 ? "F" : "C"; }

void todosLedsOff() {
  digitalWrite(led_verde, LOW);
  digitalWrite(led_amarelo, LOW);
  digitalWrite(led_vermelho, LOW);
}

// ============================================================
//  LIGA / DESLIGA
// ============================================================
void desligarSistema() {
  sistemaLigado = false;
  estadoGeral = -1;
  todosLedsOff();
  noTone(buzzer);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(getStr(str_desligando));
  delay(1000);
  lcd.clear();
  lcd.noBacklight();
  if (SERIAL_OPTION)
    Serial.println("[SISTEMA] Desligado.");
}

void ligarSistema() {
  esperarSoltarBotoes();

  sistemaLigado = true;
  estadoGeral = -1;
  lastLoggedMinute = -1;
  alertaTemperatura = false;
  alertaPressao = false;
  avisoTemperatura  = false;
  avisoPressao  = false;

  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(getStr(str_ligando));
  delay(1000);
  lcd.clear();

  menu_selecionar_peca();
  esperarSoltarBotoes();

  estadoGeral = -1;

  if (SERIAL_OPTION)
    Serial.println("[SISTEMA] Ligado.");
}

// ============================================================
//  MENU DE CONFIGURAÇÃO
// ============================================================

void usarPadrao() {
  cfgIdioma = 0; cfgUnidade = 0;
  lcd.clear(); lcd.setCursor(0, 0); lcd.print(pt_padrao);
  delay(1500); lcd.clear();
}

void menuConfigurar() {
  const unsigned long TIMEOUT = 10000;
  bool jaConfigurado = (EEPROM.read(EEPROM_MAGIC) == MAGIC_VALUE);

  if (jaConfigurado) {
    cfgIdioma  = EEPROM.read(EEPROM_IDIOMA);
    cfgUnidade = EEPROM.read(EEPROM_UNIDADE);
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print(getStr(str_carregado));
    lcd.setCursor(0, 1); lcd.print("OK=manter  >=cfg");
    unsigned long t = millis(); bool reconfigurar = false;
    while (millis() - t < TIMEOUT) {
      if (btnPress(btn_confirmar)) { reconfigurar = false; break; }
      if (btnPress(btn_proximo))   { reconfigurar = true;  break; }
    }
    if (!reconfigurar) { lcd.clear(); return; }
  }

  uint8_t idiomaTemp = cfgIdioma, unidadeTemp = cfgUnidade;
  unsigned long t = millis();

  lcd.clear(); lcd.setCursor(0, 0); lcd.print("Idioma / Language");
  while (true) {
    if (millis() - t >= TIMEOUT) { if (!jaConfigurado) usarPadrao(); return; }
    char buf[17];
    strcpy_P(buf, (char*)pgm_read_word(&nomes_idioma[idiomaTemp]));
    lcd.setCursor(0, 1); lcd.print("> "); lcd.print(buf); lcd.print("         ");
    if (btnPress(btn_proximo))   { idiomaTemp = (idiomaTemp == 0) ? 1 : 0; t = millis(); }
    if (btnPress(btn_confirmar)) { cfgIdioma = idiomaTemp; break; }
  }

  t = millis();
  lcd.clear(); lcd.setCursor(0, 0); lcd.print(getStr(str_unidade));
  while (true) {
    if (millis() - t >= TIMEOUT) { if (!jaConfigurado) usarPadrao(); return; }
    lcd.setCursor(0, 1); lcd.print("> ");
    lcd.print(unidadeTemp == 0 ? getStr(str_celsius) : getStr(str_fahrenheit));
    lcd.print("          ");
    if (btnPress(btn_proximo))   { unidadeTemp = unidadeTemp == 0 ? 1 : 0; t = millis(); }
    if (btnPress(btn_confirmar)) { cfgUnidade = unidadeTemp; break; }
  }

  EEPROM.write(EEPROM_IDIOMA,  cfgIdioma);
  EEPROM.write(EEPROM_UNIDADE, cfgUnidade);
  EEPROM.write(EEPROM_MAGIC,   MAGIC_VALUE);
  lcd.clear(); lcd.setCursor(0, 0); lcd.print(getStr(str_salvo));
  delay(1500); 
  lcd.clear();
}

// MENU DE SELEÇÃO DE PEÇAS
void menu_selecionar_peca() {
  
  uint8_t opcao = peca_selecionada;

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print(getStr(str_escolha));

  while (true) {
    // PERMITE DESLIGAR DURANTE A SELEÇÃO
    if (btnLongPress()) {
        desligarSistema();
        return;}
    lcd.setCursor(0,1);
    lcd.print("> ");
    lcd.print(nomePeca(opcao));
    lcd.print("      ");

    // PRÓXIMA PEÇA
    if (btnPress(btn_proximo)) {
      opcao++;
      if (opcao > 4) opcao = 0;
    }

    // CONFIRMAR ESCOLHA
    if (btnPress(btn_confirmar)) {
      peca_selecionada = opcao;
      break;
    }
  }

  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print(getStr(str_selecionado));
  lcd.setCursor(0,1);
  lcd.print(nomePeca(peca_selecionada));

  delayComDesligamento(3000);
  lcd.clear();
}
// FUNÇÃO PARA ACOMPANHAR O ESTOQUE
void fabricarPeca() {
  // VERIFICA O ESTADO DO AMBIENTE PARA IMPRESSÃO
  if (estadoGeral != 0) {
    lcd.clear();
    lcd.setCursor(0,0);
    lcd.print("IMPRESSAO");
    lcd.setCursor(0,1);
    lcd.print("BLOQUEADA");
    delayComDesligamento(3000);
    return;}
  
  // VERIFICA SE HÁ FILAMENTO SUFICIENTE
  if (estoque_filamento < 10) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(getStr(str_semfil));
    delayComDesligamento(3000);
    return;
  }

  // CONSOME FILAMENTO
  estoque_filamento -= 10;
  EEPROM.put(EEPROM_ESTOQUE, estoque_filamento);

  // MENSAGEM DE FABRICAÇÃO
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print(txt("Fabricacao em", "Printing in"));
  lcd.setCursor(0,1);
  lcd.print(txt("andamento...", "progress..."));
  delay(3000);

  // MENSAGEM DE CONCLUSÃO
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print(txt("Peca Concluida!", "Part Finished!"));
  delayComDesligamento(3000);
  lcd.clear();
  lcd.setCursor(0,0);
  lcd.print(txt("Estoque restante", "Filament stock"));
  lcd.setCursor(0,1);
  lcd.print(txt("do filamento:", "remaining:"));
  lcd.print(estoque_filamento);
  delayComDesligamento(4000);
  lcd.clear();

  // VOLTA PARA ESCOLHER OUTRA PEÇA
  menu_selecionar_peca();

  // FORÇA A REVALIDAÇÃO DO ESTADO
  estadoGeral = -1;
}

void delayComDesligamento(unsigned long tempo) {
  unsigned long inicio = millis();
  while (millis() - inicio < tempo) {
    if (btnLongPress()) {
      desligarSistema();
      return;
    }
    delay(10);
  }
}

const char* nomePeca(uint8_t i) {
  return (cfgIdioma == 0)
         ? nomes_pecas_pt[i]
         : nomes_pecas_en[i];
}

const char* txt(const char* pt, const char* en) {
  return cfgIdioma == 0 ? pt : en;
}

void esperarSoltarBotoes() {
  while (
    digitalRead(btn_desligar)  == LOW ||
    digitalRead(btn_proximo)   == LOW ||
    digitalRead(btn_confirmar) == LOW
  ) {
    delay(10);
  }
  delay(200);
}

// ============================================================
//  SETUP
// ============================================================
void setup() {
  pinMode(led_vermelho,  OUTPUT);
  pinMode(led_amarelo,   OUTPUT);
  pinMode(led_verde,     OUTPUT);
  pinMode(buzzer,        OUTPUT);
  pinMode(btn_desligar,  INPUT_PULLUP);
  pinMode(btn_proximo,   INPUT_PULLUP);
  pinMode(btn_confirmar, INPUT_PULLUP);

  Serial.begin(9600);
  lcd.init(); 
  lcd.backlight();

  EEPROM.get(EEPROM_ESTOQUE, estoque_filamento);
  if (estoque_filamento <= 0 || estoque_filamento > 100)
      estoque_filamento = 100;

  lcd.createChar(0, sorriso);
  lcd.createChar(3, grau);
  lcd.createChar(4, sinalPositivo);

  RTC.begin();
  // AJUSTE PARA A HORA ATUAL
  RTC.adjust(DateTime(2026, 5, 22, 11, 48, 0));

  if (!bmp.begin()) {
    lcd.clear();
    lcd.setCursor(0, 0); lcd.print("BMP180 nao");
    lcd.setCursor(0, 1); lcd.print("encontrado!");
    Serial.println("[ERRO] BMP180 nao encontrado!");
    while (1);
  }

  if (LOG_OPTION) get_log();

  // ANIMAÇÃO DE ONDA
  byte waveChar0[] = { 0x1F,0x1F,0x1F,0x1F,0x1F,0x1F,0x1F,0x1F };
  byte waveChar1[] = { 0x00,0x00,0x1F,0x1F,0x1F,0x1F,0x1F,0x1F };
  byte waveChar2[] = { 0x00,0x00,0x00,0x00,0x1F,0x1F,0x1F,0x1F };
  byte waveChar3[] = { 0x00,0x00,0x00,0x00,0x00,0x00,0x1F,0x1F };
  byte waveChar4[] = { 0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 };
  byte waveSorriso[] = { B00000, B00000, B00000, B11011, B00000, B10001, B01110, B00000 };
  lcd.createChar(0, waveChar0); lcd.createChar(1, waveChar1);
  lcd.createChar(2, waveChar2); lcd.createChar(3, waveChar3);
  lcd.createChar(4, waveChar4);

  //EXIBE A ANIMAÇÃO
  for (int pos = -7; pos <= 21; pos++) {
    for (int col = 0; col < 16; col++) {
      int d = col - pos;
      if      (d == 0)      { lcd.setCursor(col,0); lcd.write(0); lcd.setCursor(col,1); lcd.write(0); }
      else if (d==1||d==-1) { lcd.setCursor(col,0); lcd.write(1); lcd.setCursor(col,1); lcd.write(0); }
      else if (d==2||d==-2) { lcd.setCursor(col,0); lcd.write(2); lcd.setCursor(col,1); lcd.write(0); }
      else if (d==3||d==-3) { lcd.setCursor(col,0); lcd.write(3); lcd.setCursor(col,1); lcd.write(0); }
      else if (d==4||d==-4) { lcd.setCursor(col,0); lcd.write(4); lcd.setCursor(col,1); lcd.write(0); }
      else if (d==5||d==-5) {                                      lcd.setCursor(col,1); lcd.write(1); }
      else if (d==6||d==-6) {                                      lcd.setCursor(col,1); lcd.write(2); }
      else if (d==7||d==-7) {                                      lcd.setCursor(col,1); lcd.write(3); }
      else { lcd.setCursor(col,0); lcd.write(4); lcd.setCursor(col,1); lcd.write(4); }
    }
    delay(20);
  }
  lcd.clear();

  //CRIAÇÃO DOS CARACTERES DO SATELITE
  lcd.createChar(0, sat1);
  lcd.createChar(1, sat2);
  lcd.createChar(2, sat3);
  lcd.createChar(3, sat4);
  lcd.createChar(4, sat5);
  lcd.createChar(5, sat6);
  lcd.createChar(6, sat7);
  lcd.createChar(7, sat8);

  // EXIBIÇÃO DA MARCA + SATELITE
  lcd.setCursor(2, 0); lcd.print("AstroLab");
  lcd.setCursor(12, 0); lcd.write(byte(0));
  lcd.setCursor(13, 0); lcd.write(byte(1));
  lcd.setCursor(14, 0); lcd.write(byte(2));
  lcd.setCursor(15, 0); lcd.write(byte(3));
  lcd.setCursor(12, 1); lcd.write(byte(4));
  lcd.setCursor(13, 1); lcd.write(byte(5));
  lcd.setCursor(14, 1); lcd.write(byte(6));
  lcd.setCursor(15, 1); lcd.write(byte(7));
  delay(2000);

  lcd.createChar(3, grau);
  lcd.createChar(4, sinalPositivo);

  menuConfigurar();

  lcd.setCursor(0, 0); lcd.print(getStr(str_bemvindo));
  lcd.setCursor(0, 1); lcd.print(getStr(str_iniciando));
  delay(2000); 
  lcd.clear();

  menu_selecionar_peca();
  lcd.clear();

  todosLedsOff();
  digitalWrite(led_verde, HIGH);

  ultimaLeitura = millis() - INTERVALO_LEITURA;
}

// ============================================================
//  LOOP
// ============================================================
void loop() {
  if (btnLongPress()) {
    if (sistemaLigado) desligarSistema();
    else               ligarSistema();
  }
  if (!sistemaLigado) return;

  // FABRICA A PEÇA QUANDO ESTÁ LIBERADO
  if (btnPress(btn_confirmar)) {
    fabricarPeca();}

  DateTime now      = RTC.now();
  DateTime ajustado = DateTime(now.unixtime() + UTC_OFFSET * 3600L);

  // ATUALIZAÇÃO A CADA 30 SEGUNDOS
  if (millis() - ultimaLeitura >= INTERVALO_LEITURA) {
      ultimaLeitura = millis();

      float temperatura = bmp.readTemperature();
      float pressao     = bmp.readPressure() / 100.0;

      // VERIFICA O BLOQUEIO
      alertaTemperatura = temperatura < trigger_t_min ||
                          temperatura > trigger_t_max;

      alertaPressao = pressao < trigger_p_min ||
                      pressao > trigger_p_max;

      // VERIFICA O AVISO
      avisoTemperatura = !alertaTemperatura &&
                        (temperatura < (trigger_t_min + MARGEM_TEMP) ||
                          temperatura > (trigger_t_max - MARGEM_TEMP));

      avisoPressao = !alertaPressao &&
                    (pressao < (trigger_p_min + MARGEM_PRESS) ||
                      pressao > (trigger_p_max - MARGEM_PRESS));

      ultimaTemp = temperatura;
      ultimaPressao = pressao;

      if (alertaTemperatura || alertaPressao)
          salvarEEPROM(ajustado);

      if (SERIAL_OPTION) {
          Serial.print("Temp: ");
          Serial.print(toDisplay(temperatura));
          Serial.print(unidadeStr());
          Serial.print(" | Pressao: ");
          Serial.print(pressao);
          Serial.println(" hPa");
      }
    }

  // DETERMINA O ESTADO
  int novoEstado;
  if      (alertaTemperatura || alertaPressao) novoEstado = 2; // bloqueado
  else if (avisoTemperatura  || avisoPressao)  novoEstado = 1; // aviso
  else                                         novoEstado = 0; // liberado

  // TRANSCRIÇÃO DE ESTADO
  if (novoEstado != estadoGeral) {
    estadoGeral = novoEstado;
    todosLedsOff(); noTone(buzzer);
    lcd.clear();

    if (estadoGeral == 0) {
      // LIBERADO — LED VERDE ACENDE E FICA FIXO
      if (estoque_filamento < 10) {
      estadoGeral = 2;
      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print(txt("NO FILAMENTO", "NO FILAMENT"));
      lcd.setCursor(0,1);
      lcd.print(txt("Reabastecer", "Refill"));
      digitalWrite(led_vermelho, HIGH);
      return;}

      if (!sistemaLigado) return;

      digitalWrite(led_verde, HIGH);
      DateTime aj2 = DateTime(RTC.now().unixtime() + UTC_OFFSET * 3600L);
      atualizarLCD(aj2, ultimaTemp, ultimaPressao);
      delayComDesligamento(3000);

      lcd.clear();
      lcd.setCursor(0,0);
      lcd.print(txt("Pressione OK", "Press OK"));
      lcd.setCursor(0,1);
      lcd.print(txt("para fabricar", "to print"));

    } else if (estadoGeral == 1) {
      // AVISO — LED AMARELO PISCANDO, SEM BUZZER
      mostrandoTemp = true; tempoAlternar = millis();
      digitalWrite(led_amarelo, HIGH);
      if (avisoTemperatura)
        exibirAlertaLCD(getStr(str_cuidado),
          getStr(str_temperatura) + String(": ") + String(toDisplay(ultimaTemp), 1) + unidadeStr());
      else
        exibirAlertaLCD(getStr(str_cuidado),
          getStr(str_pressao) + String(": ") + String((int)ultimaPressao) + "hPa");

    } else if (estadoGeral == 2) {
      // BLOQUEADO — LED VERMELHO PISCANDO + BUZZER
      mostrandoTemp = true; tempoAlternar = millis();
      digitalWrite(led_vermelho, HIGH);
      if (alertaTemperatura)
        exibirAlertaLCD(getStr(str_bloqueado),
          getStr(str_temperatura) + String(": ") + String(toDisplay(ultimaTemp), 1) + unidadeStr());
      else
        exibirAlertaLCD(getStr(str_bloqueado),
          getStr(str_pressao) + String(": ") + String((int)ultimaPressao) + "hPa");
      salvarEEPROM(ajustado);
    }
  }

  // AÇÕES CONTÍNUAS — ESTADO 1: AMARELO PISCA SUAVEMENTE, SEM BUZZER
  if (estadoGeral == 1) {
    if (millis() - tempoPiscar >= 800) {
      tempoPiscar = millis(); estadoPiscar = !estadoPiscar;
      digitalWrite(led_amarelo, estadoPiscar ? HIGH : LOW);
    }
    if ((avisoTemperatura && avisoPressao) && millis() - tempoAlternar >= 3000) {
      tempoAlternar = millis(); mostrandoTemp = !mostrandoTemp;
      if (mostrandoTemp)
        exibirAlertaLCD(getStr(str_cuidado),
          getStr(str_temperatura) + String(": ") + String(toDisplay(ultimaTemp), 1) + unidadeStr());
      else
        exibirAlertaLCD(getStr(str_cuidado),
          getStr(str_pressao) + String(": ") + String((int)ultimaPressao) + "hPa");
    }
  }

  // AÇÕES CONTÍNUAS — ESTADO 2: VERMELHO PISCA RÁPIDO + BUZZER
  if (estadoGeral == 2) {
    if (millis() - tempoPiscar >= 300) {
      tempoPiscar = millis(); estadoPiscar = !estadoPiscar;
      digitalWrite(led_vermelho, estadoPiscar ? HIGH : LOW);
      if (estadoPiscar) tone(buzzer, 1000, 150);
    }
    if ((alertaTemperatura && alertaPressao) && millis() - tempoAlternar >= 3000) {
      tempoAlternar = millis(); mostrandoTemp = !mostrandoTemp;
      if (mostrandoTemp)
        exibirAlertaLCD(getStr(str_bloqueado),
          getStr(str_temperatura) + String(": ") + String(toDisplay(ultimaTemp), 1) + unidadeStr());
      else
        exibirAlertaLCD(getStr(str_bloqueado),
          getStr(str_pressao) + String(": ") + String((int)ultimaPressao) + "hPa");
    }
  }
}

// ============================================================
//  FUNÇÕES AUXILIARES
// ============================================================
void exibirAlertaLCD(String linha0, String linha1) {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (linha0.length() > 16) linha0 = linha0.substring(0, 16);
  lcd.print(linha0);
  lcd.setCursor(0, 1);
  if (linha1.length() > 16) linha1 = linha1.substring(0, 16);
  lcd.print(linha1);
}

void atualizarLCD(DateTime dt, float temp, float pressao) {
  lcd.setCursor(0, 0);
  lcd.print(dt.day()    < 10 ? "0" : ""); lcd.print(dt.day());    lcd.print("/");
  lcd.print(dt.month()  < 10 ? "0" : ""); lcd.print(dt.month());  lcd.print(" ");
  lcd.print(dt.hour()   < 10 ? "0" : ""); lcd.print(dt.hour());   lcd.print(":");
  lcd.print(dt.minute() < 10 ? "0" : ""); lcd.print(dt.minute());
  lcd.setCursor(0, 1);
  lcd.print(toDisplay(temp), 1); lcd.write(byte(3)); lcd.print(unidadeStr()); lcd.print(" ");
  lcd.write(byte(4)); lcd.print(" "); lcd.print((int)pressao); lcd.print("hPa");
}

void salvarEEPROM(DateTime timestamp) {
  float temperatura = bmp.readTemperature();
  float pressao     = bmp.readPressure() / 100.0;
  int tempInt  = (int)(temperatura * 100);
  int pressInt = (int)(pressao * 10);
  EEPROM.put(currentAddress,     (long)timestamp.unixtime());
  EEPROM.put(currentAddress + 4, tempInt);
  EEPROM.put(currentAddress + 6, pressInt);
  getNextAddress();
  if (SERIAL_OPTION) {
    Serial.print("[EEPROM] Salvo — ");
    Serial.print(timestamp.day()    < 10 ? "0" : ""); Serial.print(timestamp.day());    Serial.print("/");
    Serial.print(timestamp.month()  < 10 ? "0" : ""); Serial.print(timestamp.month());  Serial.print("/");
    Serial.print(timestamp.year());                                                       Serial.print(" ");
    Serial.print(timestamp.hour()   < 10 ? "0" : ""); Serial.print(timestamp.hour());   Serial.print(":");
    Serial.print(timestamp.minute() < 10 ? "0" : ""); Serial.print(timestamp.minute()); Serial.print(" | ");
    Serial.print("Temp: "); Serial.print(toDisplay(temperatura)); Serial.print(unidadeStr()); Serial.print(" | ");
    Serial.print("Pressao: "); Serial.print(pressao); Serial.println(" hPa");
  }
}

void getNextAddress() {
  currentAddress += recordSize;
  if (currentAddress >= endAddress) currentAddress = 0;
}

void get_log() {
  Serial.println("======================================");
  Serial.println("        LOG DA EEPROM — AstroLab      ");
  Serial.println("======================================");
  Serial.println("Timestamp            Temp    Pressao");
  Serial.println("--------------------------------------");
  bool semDados = true;
  for (int address = 0; address < endAddress; address += recordSize) {
    long timeStamp; int tempInt, pressInt;
    EEPROM.get(address,     timeStamp);
    EEPROM.get(address + 4, tempInt);
    EEPROM.get(address + 6, pressInt);
    if (timeStamp == (long)0xFFFFFFFF || timeStamp == 0) continue;
    semDados = false;
    float temperatura = tempInt  / 100.0;
    float pressao     = pressInt / 10.0;
    DateTime dt = DateTime(timeStamp);
    Serial.print(dt.day()    < 10 ? "0" : ""); Serial.print(dt.day());    Serial.print("/");
    Serial.print(dt.month()  < 10 ? "0" : ""); Serial.print(dt.month());  Serial.print("/");
    Serial.print(dt.year());                                                Serial.print(" ");
    Serial.print(dt.hour()   < 10 ? "0" : ""); Serial.print(dt.hour());   Serial.print(":");
    Serial.print(dt.minute() < 10 ? "0" : ""); Serial.print(dt.minute()); Serial.print("  ");
    Serial.print(toDisplay(temperatura)); Serial.print(unidadeStr()); Serial.print("   ");
    Serial.print(pressao); Serial.println(" hPa");
  }
  if (semDados) Serial.println("Nenhum registro encontrado.");
  Serial.println("======================================");
}