# PlantaComSistemasEmbarcados

## Sistema de Irrigação Automatizada por Umidade do Solo

Sistema desenvolvido para Arduino Uno.

### Situação-problema

Uma horta automatizada pode desperdiçar água ao irrigar quando o solo já possui umidade suficiente ou tentar ligar a bomba com o reservatório vazio. O sistema deve evitar essas situações e realizar a rega em ciclos temporizados.

### Entradas e saídas digitais

- **Entradas:** botão de irrigação manual, configurado com pull-up interno, e chave boia para detectar o nível mínimo do reservatório.
- **Saídas:** relé da eletrobomba e LED de alerta de falta d'água.

### Sensor de umidade do solo

O sistema utiliza um sensor higrômetro capacitivo, com leitura analógica calibrada para medir a umidade do solo. A leitura diminui conforme o solo fica mais úmido: aproximadamente 819 corresponde a solo seco (0%) e 410 a solo completamente molhado (100%).

### Display

LCD de 16 caracteres × 2 linhas, controlado com a biblioteca `LiquidCrystal`. A inicialização usa `visor.begin(16, 2)`; a posição e o conteúdo são definidos com `visor.setCursor` e `visor.print`.

- **Construção:** LCD, moldura (bezel), Zebra e PCB, com backlight LED amarelo-verde de +5 V.
- **Tipo:** STN, modo amarelo-verde, transflectivo, posição 6 horas.
- **Alimentação:** entrada única de +5 V. Para acionamento em 3,3 V, há uma versão especial com conversor DC/DC integrado.
- **Controlador:** ST7066U-0A.

### Implementação

O projeto pode ser montado em hardware físico ou simulado no [Wokwi](https://wokwi.com/). Na simulação, o sensor higrômetro pode ser substituído por um potenciômetro.

#### Circuito no Wokwi

Crie um projeto Arduino Uno no Wokwi, copie o [programa](sketch.ino) e o [diagrama](diagram.json) para as abas correspondentes e adicione a biblioteca LiquidCrystal pelo Gerenciador de Bibliotecas. O arquivo [libraries.txt](libraries.txt) indica a versão utilizada. O LCD segue a pinagem do Exercício 05 da Aula 07.

| Componente | Pino no Arduino Uno | Comportamento esperado no firmware |
| --- | --- | --- |
| LCD paralelo 16×2 | D8 (RS), D9 (E), D4 a D7 (dados) | Modo de 4 bits, com RW ligado ao GND |
| Botão de rega manual | D10 | `INPUT_PULLUP`, pressionado em `LOW` |
| Chave boia simulada | D11 | `INPUT_PULLUP`, esquerda em `LOW` (nível OK) e direita em `HIGH` (nível baixo, posição inicial) |
| Potenciômetro de umidade | A0 | Calibração invertida: ADC 819 ≈ 0% (seco) e ADC 410 ≈ 100% (molhado); valores fora da faixa são limitados a 0–100% |
| LED vermelho de alerta | D12 | Acende em `HIGH` |
| LED integrado do Uno | D13 (`LED_BUILTIN`) | Pisca a cada 500 ms |
| Módulo relé | D3 | Saída ativa em `LOW`; a bomba simulada é alimentada pelo contato COM–NC e inicia desligada em `HIGH` |

#### Como demonstrar a rega

1. Inicie a simulação com a chave boia à direita. O visor mostra o bloqueio por nível baixo, o LED vermelho acende e a bomba fica desligada.
2. Mova a chave para a esquerda e ajuste o potenciômetro até o visor mostrar menos de 35%. A bomba liga por até 1 segundo; durante os 30 segundos até a próxima rega, a segunda linha do LCD mostra `Intervalo: Ns` com o tempo restante.
3. Durante a rega automática, aumente a umidade até 35% ou mais para encerrar o ciclo. Se mover a chave boia para a direita durante qualquer rega, a bomba também desliga na hora.
4. Com água no reservatório e fora da pausa, pressione o botão azul para iniciar um ciclo manual de até 1 segundo, mesmo com o solo úmido. Pedidos durante a rega, a pausa ou o bloqueio são descartados.

O potenciômetro começa perto de 50%. Para o sensor físico, ajuste `LEITURA_SECA` e `LEITURA_UMIDA` com as leituras medidas no solo seco e completamente molhado. Os limites e os tempos da demonstração ficam no início do programa.
