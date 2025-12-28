#include <LiquidCrystal_I2C.h>
#include <Servo.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Estados da máquina
enum Estado {
  MONITORAR = 0,
  PREPARAR_JOGO = 1,
  MOSTRAR_SEQUENCIA = 2,
  JOGADOR_ENTRADA = 3,
  VERIFICAR = 4,
  ESPERAR_AFASTAR = 5
};

Estado estadoAtual = MONITORAR;

// pinos
const int led1 = 13;
const int led2 = 12;
const int led3 = 11;
const int leds[] = { led1, led2, led3 };

const int botao1 = 10;
const int botao2 = 9;
const int botao3 = 8;

const int trigger = 5;
const int echo = 6;

int buzzer = 7;

// padrões
const int padrao1[] = { 1, 2, 3 };
const int padrao2[] = { 1, 3, 2 };
const int padrao3[] = { 2, 1, 3 };
const int padrao4[] = { 2, 3, 1 };
const int padrao5[] = { 3, 1, 2 };
const int padrao6[] = { 3, 2, 1 };
const int* padroes[] = { padrao1, padrao2, padrao3, padrao4, padrao5, padrao6 };

int sequencia[3];
int entrada[3];
int posSeq = 0;
int posJogador = 0;

Servo servoMotor;

// millis
unsigned long tAgora;
unsigned long tempoLCD = 0;

float dist = 0;

// nome da cor
String nomeCor(int n) {
  if (n == 1) return "VERMELHO";
  if (n == 2) return "AMARELO";
  return "VERDE";
}

void escreva(const char* a, const char* b) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(a);
  lcd.setCursor(0, 1);
  lcd.print(b);
}

// ultrassom
void lerDistancia() {
  digitalWrite(trigger, LOW);
  delayMicroseconds(5);
  digitalWrite(trigger, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigger, LOW);

  long duracao = pulseIn(echo, HIGH, 25000);
  if (duracao > 0) dist = duracao / 58.0;
}

void buzzerOff() {
  noTone(buzzer);
}

void setup() {
  lcd.init();
  lcd.backlight();

  pinMode(trigger, OUTPUT);
  pinMode(echo, INPUT);

  pinMode(buzzer, OUTPUT);

  pinMode(led1, OUTPUT);
  pinMode(led2, OUTPUT);
  pinMode(led3, OUTPUT);

  pinMode(botao1, INPUT);
  pinMode(botao2, INPUT);
  pinMode(botao3, INPUT);

  servoMotor.attach(3);
  servoMotor.write(90);  // neutro

  randomSeed(analogRead(A0));
}

void loop() {

  tAgora = millis();
  lerDistancia();

  switch (estadoAtual) {

    case MONITORAR:

      if (dist > 17 && dist <= 30) {
        escreva("OBJETO", "DETECTADO");
        tone(buzzer, 2000);
      } else if (dist > 8 && dist <= 16) {
        escreva("OBJETO SE", "APROXIMANDO");
        tone(buzzer, 2000);
      } else if (dist > 0 && dist <= 7) {
        escreva("PERIGO", "OBJETO PROXIMO");
        tone(buzzer, 2000);


        if (tAgora - tempoLCD >= 800) {
          tempoLCD = tAgora;
          escreva("INICIAR SISTEMA", "DE DEFESA");
        }

        estadoAtual = PREPARAR_JOGO;
        buzzerOff();
        lcd.clear();
        break;
      } else {
        buzzerOff();
        lcd.clear();
      }

      break;

    case PREPARAR_JOGO:
      escreva("LEMBRE", "");

      {
        int escolha = random(0, 6);
        const int* pad = padroes[escolha];
        for (int i = 0; i < 3; i++) sequencia[i] = pad[i];
      }

      posSeq = 0;

      estadoAtual = MOSTRAR_SEQUENCIA;
      break;

    case MOSTRAR_SEQUENCIA:

      delay(800);

      for (int i = 0; i < 3; i++) {

        lcd.clear();
        lcd.setCursor(0, 1);
        lcd.print(nomeCor(sequencia[i]));

        digitalWrite(leds[0], LOW);
        digitalWrite(leds[1], LOW);
        digitalWrite(leds[2], LOW);

        digitalWrite(leds[sequencia[i] - 1], HIGH);

        delay(1200);

        digitalWrite(leds[sequencia[i] - 1], LOW);
        delay(200);
      }

      escreva("REPRODUZA", "A SEQUENCIA");
      posJogador = 0;

      estadoAtual = JOGADOR_ENTRADA;
      break;

    case JOGADOR_ENTRADA:

      buzzerOff();

      if (posJogador < 3) {

        int press = 0;

        if (digitalRead(botao1) == HIGH) press = 1;
        if (digitalRead(botao2) == HIGH) press = 2;
        if (digitalRead(botao3) == HIGH) press = 3;

        if (press != 0) {

          entrada[posJogador] = press;


          digitalWrite(leds[press - 1], HIGH);
          delay(200);
          digitalWrite(leds[press - 1], LOW);

          posJogador++;

          while (digitalRead(botao1) == HIGH || digitalRead(botao2) == HIGH || digitalRead(botao3) == HIGH);
          delay(100);
        }
      } else {
        estadoAtual = VERIFICAR;
      }

      break;

    case VERIFICAR:
      {
        bool ok = true;
        for (int i = 0; i < 3; i++) {
          if (entrada[i] != sequencia[i]) ok = false;
        }

        if (ok) {
          escreva("SEQUENCIA", "CORRETA");

          servoMotor.write(80);
          delay(1000);

          servoMotor.write(91);
          delay(5000);

          servoMotor.write(100);
          delay(1350);

          servoMotor.write(91);

        } else {
          escreva("SEQUENCIA", "ERRADA");
          tone(buzzer, 1500);
        }

        estadoAtual = ESPERAR_AFASTAR;
        break;
      }

    case ESPERAR_AFASTAR:

      // só desliga o buzzer quando o objeto se afastar
      if (dist > 15) {
        buzzerOff();
        estadoAtual = MONITORAR;
        lcd.clear();
      }

      break;
  }
}