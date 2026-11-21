#include <LiquidCrystal.h>

LiquidCrystal visor(8, 9, 4, 5, 6, 7);

const int PINO_UMIDADE = A0;
const int PINO_BOTAO = 10;
const int PINO_BOIA = 11;
const int PINO_RELE = 3;
const int PINO_ALERTA = 12;
const int LEITURA_SECA = 0;
const int LEITURA_UMIDA = 1023;
const int LIMITE_UMIDADE = 35;

const unsigned long DURACAO_REGA = 5000;
const unsigned long DURACAO_PAUSA = 10000;
const unsigned long INTERVALO_VISOR = 250;
const unsigned long INTERVALO_PISCADA = 500;
const unsigned long TEMPO_BOTAO = 30;

bool bombaLigada = false;
bool regaManual = false;
bool emPausa = false;
unsigned long inicioRega = 0;
unsigned long inicioPausa = 0;

bool leituraAnteriorBotao = false;
bool botaoEstavel = false;
unsigned long instanteMudancaBotao = 0;

unsigned long ultimaAtualizacaoVisor = 0;
unsigned long ultimaPiscada = 0;
bool ledIntegradoLigado = false;

int lerUmidade() {
  int leitura = analogRead(PINO_UMIDADE);
  int umidade = (leitura - LEITURA_SECA) * 100L / (LEITURA_UMIDA - LEITURA_SECA);

  if (umidade < 0) {
    umidade = 0;
  } else if (umidade > 100) {
    umidade = 100;
  }

  return umidade;
}

void mostrarSituacao(int umidade, bool temAgua) {
  char linha[21];
  visor.setCursor(0, 0);
  sprintf(linha, "Umidade: %3d%%       ", umidade);
  visor.print(linha);

  visor.setCursor(0, 1);
  if (temAgua) {
    visor.print("Reservatorio: OK    ");
  } else {
    visor.print("Reservatorio: BAIXO ");
  }

  visor.setCursor(0, 2);
  if (bombaLigada) {
    visor.print("Bomba: LIGADA       ");
  } else {
    visor.print("Bomba: DESLIGADA    ");
  }

  visor.setCursor(0, 3);
  if (!temAgua) {
    visor.print("Rega bloqueada      ");
  } else if (bombaLigada && regaManual) {
    visor.print("Rega manual         ");
  } else if (bombaLigada) {
    visor.print("Rega automatica     ");
  } else if (emPausa) {
    visor.print("Pausa entre regas   ");
  } else {
    visor.print("Solo umido          ");
  }
}

void setup() {
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  pinMode(PINO_BOIA, INPUT_PULLUP);
  pinMode(PINO_RELE, OUTPUT);
  digitalWrite(PINO_RELE, LOW);
  pinMode(PINO_ALERTA, OUTPUT);
  pinMode(LED_BUILTIN, OUTPUT);

  botaoEstavel = digitalRead(PINO_BOTAO) == LOW;
  leituraAnteriorBotao = botaoEstavel;

  visor.begin(20, 4);
}

void loop() {
  unsigned long agora = millis();
  int umidade = lerUmidade();
  bool temAgua = digitalRead(PINO_BOIA) == LOW;
  bool leituraBotao = digitalRead(PINO_BOTAO) == LOW;
  bool pedidoManual = false;
  if (leituraBotao != leituraAnteriorBotao) {
    leituraAnteriorBotao = leituraBotao;
    instanteMudancaBotao = agora;
  }
  if (agora - instanteMudancaBotao >= TEMPO_BOTAO && leituraBotao != botaoEstavel) {
    botaoEstavel = leituraBotao;
    pedidoManual = botaoEstavel;
  }

  if (emPausa && agora - inicioPausa >= DURACAO_PAUSA) {
    emPausa = false;
  }

  if (bombaLigada) {
    if (!temAgua || agora - inicioRega >= DURACAO_REGA || (!regaManual && umidade >= LIMITE_UMIDADE)) {
      digitalWrite(PINO_RELE, LOW);
      bombaLigada = false;
      emPausa = true;
      inicioPausa = agora;
    }
  } else if (temAgua && !emPausa && (pedidoManual || umidade < LIMITE_UMIDADE)) {
    regaManual = pedidoManual;
    inicioRega = agora;
    bombaLigada = true;
    digitalWrite(PINO_RELE, HIGH);
  }
  digitalWrite(PINO_ALERTA, temAgua ? LOW : HIGH);
  if (agora - ultimaPiscada >= INTERVALO_PISCADA) {
    ultimaPiscada = agora;
    ledIntegradoLigado = !ledIntegradoLigado;
    digitalWrite(LED_BUILTIN, ledIntegradoLigado ? HIGH : LOW);
  }

  if (agora - ultimaAtualizacaoVisor >= INTERVALO_VISOR) {
    ultimaAtualizacaoVisor = agora;
    mostrarSituacao(umidade, temAgua);
  }
}
