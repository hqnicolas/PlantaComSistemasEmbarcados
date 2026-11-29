#include <LiquidCrystal.h>

LiquidCrystal visor(8, 9, 4, 5, 6, 7);

const int PINO_UMIDADE = A0;
const int PINO_BOTAO = 10;
const int PINO_BOIA = 11;
const int PINO_RELE = 3;
const int NIVEL_RELE_LIGADO = LOW;
const int NIVEL_RELE_DESLIGADO = HIGH;
const int PINO_ALERTA = 12;
const int LEITURA_SECA = 819;
const int LEITURA_UMIDA = 410;
const int LIMITE_UMIDADE = 35;

const unsigned long DURACAO_REGA = 1000;
const unsigned long DURACAO_PAUSA = 30000;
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

void mostrarSituacao(int umidade, bool temAgua, unsigned long agora) {
  char linha[17];
  if (temAgua) {
    snprintf(linha, sizeof(linha), "Umid:%3d%% R:OK", umidade);
  } else {
    snprintf(linha, sizeof(linha), "Umid:%3d%%", umidade);
  }
  mostrarLinha(0, linha);

  if (!temAgua) {
    mostrarLinha(1, "Sem agua: BLOQ");
  } else if (bombaLigada && regaManual) {
    mostrarLinha(1, "Rega manual ON");
  } else if (bombaLigada) {
    mostrarLinha(1, "Rega auto ON");
  } else if (emPausa) {
    unsigned long decorrido = agora - inicioPausa;
    unsigned long restante = DURACAO_PAUSA - decorrido;
    unsigned long segundosRestantes = (restante + 999) / 1000;
    snprintf(linha, sizeof(linha), "Intervalo: %lus", segundosRestantes);
    mostrarLinha(1, linha);
  } else {
    mostrarLinha(1, "B:OFF Solo OK");
  }
}

void setup() {
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  pinMode(PINO_BOIA, INPUT_PULLUP);
  digitalWrite(PINO_RELE, NIVEL_RELE_DESLIGADO);
  pinMode(PINO_RELE, OUTPUT);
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
      digitalWrite(PINO_RELE, NIVEL_RELE_DESLIGADO);
      bombaLigada = false;
      emPausa = true;
      inicioPausa = agora;
    }
  } else if (temAgua && !emPausa && (pedidoManual || umidade < LIMITE_UMIDADE)) {
    regaManual = pedidoManual;
    inicioRega = agora;
    bombaLigada = true;
    digitalWrite(PINO_RELE, NIVEL_RELE_LIGADO);
  }
  digitalWrite(PINO_ALERTA, temAgua ? LOW : HIGH);
  if (agora - ultimaPiscada >= INTERVALO_PISCADA) {
    ultimaPiscada = agora;
    ledIntegradoLigado = !ledIntegradoLigado;
    digitalWrite(LED_BUILTIN, ledIntegradoLigado ? HIGH : LOW);
  }

  if (agora - ultimaAtualizacaoVisor >= INTERVALO_VISOR) {
    ultimaAtualizacaoVisor = agora;
    mostrarSituacao(umidade, temAgua, agora);
  }
}
