#include <LiquidCrystal.h>

LiquidCrystal visor(8, 9, 4, 5, 6, 7);

const int PINO_UMIDADE = A0;
const int PINO_BOTAO = 10;
const int PINO_BOIA = 11;
const int PINO_RELE = 3;
const int PINO_ALERTA = 12;
const int LEITURA_SECA = 819;
const int LEITURA_UMIDA = 410;
const int LIMITE_UMIDADE = 35;

bool bombaLigada = false;
bool regaManual = false;
bool emPausa = false;
bool aguardandoPreAviso = false;
bool alertaFaltaAguaAtivo = false;
bool pedidoManualPendente = false;
unsigned long inicioRega = 0;
unsigned long inicioPausa = 0;
unsigned long inicioFaseAlerta = 0;
byte piscadasAlerta = 0;
bool alertaLedLigado = false;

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
  int tamanho = 0;
  while (tamanho < 16 && texto[tamanho]) {
    tamanho++;
  }
  int inicio = (16 - tamanho) / 2;

  visor.setCursor(0, linha);
  for (int coluna = 0; coluna < 16; coluna++) {
    if (coluna >= inicio && coluna < inicio + tamanho) {
      visor.print(texto[coluna - inicio]);
    } else {
      visor.print(' ');
    }
  }
}

void mostrarSituacao(int umidade, bool temAgua, unsigned long agora) {
  char linha[17];
  if (!temAgua) {
    mostrarLinha(0, "Nivel baixo");
    mostrarLinha(1, "BLOQUEADO");
  } else {
    snprintf(linha, sizeof(linha), "Umidade: %d%%", umidade);
    mostrarLinha(0, linha);

    if (bombaLigada && regaManual) {
      mostrarLinha(1, "Rega manual");
    } else if (bombaLigada) {
      mostrarLinha(1, "Rega automatica");
    } else if (aguardandoPreAviso) {
      mostrarLinha(1, "Preparando rega");
    } else if (emPausa) {
      unsigned long decorrido = agora - inicioPausa;
      unsigned long restante = 30000UL - decorrido;
      unsigned long segundosRestantes = (restante + 999UL) / 1000UL;
      snprintf(linha, sizeof(linha), "Intervalo: %lu s", segundosRestantes);
      mostrarLinha(1, linha);
    } else {
      mostrarLinha(1, "Solo umido");
    }
  }
}

void iniciarPreAviso(bool pedidoManual, unsigned long agora) {
  aguardandoPreAviso = true;
  pedidoManualPendente = pedidoManual;
  piscadasAlerta = 0;
  alertaLedLigado = true;
  inicioFaseAlerta = agora;
  digitalWrite(PINO_ALERTA, HIGH);
}

void cancelarPreAviso() {
  aguardandoPreAviso = false;
  pedidoManualPendente = false;
  alertaLedLigado = false;
  digitalWrite(PINO_ALERTA, LOW);
}

bool atualizarAlerta(bool temAgua, unsigned long agora) {
  if (!temAgua) {
    if (!alertaFaltaAguaAtivo) {
      alertaFaltaAguaAtivo = true;
      piscadasAlerta = 0;
      alertaLedLigado = true;
      inicioFaseAlerta = agora;
      digitalWrite(PINO_ALERTA, HIGH);
      return false;
    }

    unsigned long tempoFase = 100UL;
    if (!alertaLedLigado && piscadasAlerta >= 3) {
      tempoFase = 1000UL;
    }

    if (agora - inicioFaseAlerta >= tempoFase) {
      inicioFaseAlerta = agora;
      if (alertaLedLigado) {
        alertaLedLigado = false;
        piscadasAlerta++;
        digitalWrite(PINO_ALERTA, LOW);
      } else {
        if (piscadasAlerta >= 3) {
          piscadasAlerta = 0;
        }
        alertaLedLigado = true;
        digitalWrite(PINO_ALERTA, HIGH);
      }
    }
    return false;
  }

  if (alertaFaltaAguaAtivo) {
    alertaFaltaAguaAtivo = false;
    piscadasAlerta = 0;
    alertaLedLigado = false;
    digitalWrite(PINO_ALERTA, LOW);
  }

  if (!aguardandoPreAviso) {
    return false;
  }

  if (agora - inicioFaseAlerta >= 100UL) {
    inicioFaseAlerta = agora;
    if (alertaLedLigado) {
      alertaLedLigado = false;
      piscadasAlerta++;
      digitalWrite(PINO_ALERTA, LOW);
    } else if (piscadasAlerta < 3) {
      alertaLedLigado = true;
      digitalWrite(PINO_ALERTA, HIGH);
    } else {
      return true;
    }
  }
  return false;
}

void setup() {
  pinMode(PINO_BOTAO, INPUT_PULLUP);
  pinMode(PINO_BOIA, INPUT_PULLUP);
  digitalWrite(PINO_RELE, HIGH);
  pinMode(PINO_RELE, OUTPUT);
  pinMode(PINO_ALERTA, OUTPUT);
  digitalWrite(PINO_ALERTA, LOW);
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
  if (agora - instanteMudancaBotao >= 30UL && leituraBotao != botaoEstavel) {
    botaoEstavel = leituraBotao;
    pedidoManual = botaoEstavel;
  }

  if (emPausa && agora - inicioPausa >= 30000UL) {
    emPausa = false;
  }

  if (bombaLigada) {
    if (!temAgua || agora - inicioRega >= 1000UL || (!regaManual && umidade >= LIMITE_UMIDADE)) {
      digitalWrite(PINO_RELE, HIGH);
      bombaLigada = false;
      emPausa = true;
      inicioPausa = agora;
    }
  }

  if (aguardandoPreAviso &&
      (!temAgua || emPausa || (!pedidoManualPendente && umidade >= LIMITE_UMIDADE))) {
    cancelarPreAviso();
  }

  bool preAvisoConcluido = atualizarAlerta(temAgua, agora);
  if (preAvisoConcluido && aguardandoPreAviso && temAgua && !emPausa &&
      (pedidoManualPendente || umidade < LIMITE_UMIDADE)) {
    regaManual = pedidoManualPendente;
    aguardandoPreAviso = false;
    pedidoManualPendente = false;
    inicioRega = agora;
    bombaLigada = true;
    digitalWrite(PINO_RELE, LOW);
  }

  if (!bombaLigada && !aguardandoPreAviso && temAgua && !emPausa &&
      (pedidoManual || umidade < LIMITE_UMIDADE)) {
    iniciarPreAviso(pedidoManual, agora);
  }

  if (agora - ultimaPiscada >= 500UL) {
    ultimaPiscada = agora;
    ledIntegradoLigado = !ledIntegradoLigado;
    digitalWrite(LED_BUILTIN, ledIntegradoLigado ? HIGH : LOW);
  }

  if (agora - ultimaAtualizacaoVisor >= 250UL) {
    ultimaAtualizacaoVisor = agora;
    mostrarSituacao(umidade, temAgua, agora);
  }
}
