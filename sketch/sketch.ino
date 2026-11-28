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

void mostrarLinha(int linha, const char *texto) {
  visor.setCursor(0, linha);
  for (int coluna = 0; coluna < 16; coluna++) {
    if (*texto) {
      visor.print(*texto++);
    } else {
      visor.print(' ');
    }
  }
}

void mostrarSituacao(int umidade, bool temAgua) {
  char linha[17];
  snprintf(linha, sizeof(linha), "U:%3d%% R:%s", umidade, temAgua ? "OK" : "BAIXO");
  mostrarLinha(0, linha);

  if (!temAgua) {
    mostrarLinha(1, "Sem agua: BLOQ");
  } else if (bombaLigada && regaManual) {
    mostrarLinha(1, "Rega manual ON");
  } else if (bombaLigada) {
    mostrarLinha(1, "Rega auto ON");
  } else if (emPausa) {
    mostrarLinha(1, "Rega em pausa");
  } else {
    mostrarLinha(1, "B:OFF Solo OK");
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

  visor.begin(16, 2);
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
