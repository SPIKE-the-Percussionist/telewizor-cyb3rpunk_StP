 //***********************************************************************************************************************************************
//**                                                         RAZMASYNTH TELEWIZOR FR4 - SPIKE CYBERPUNK
//**                                                     (c) Benoit Bender & Kévin Tkac 2016/2026
//**                                                    
//**
//***********************************************************************************************************************************************

/*INFO:
 
 
 -Ressource de la librairie: https://code.google.com/p/arduino-tvout/
 
 Cablage de l'arduino Uno:
 -Sortie Sync sur Digital 9 + resistance de 1K (Sur les petits écran de Telewizor c'est 750r)
 -Sortie Video sur Digital 7 + Resistance 470r (Chez moi c'est 330r) Les deux sorties sont sommés par ces resistances pour former le signal composite.
 -Sortie audio de la librairie TVout sur digital 11, pas utilisé.
 -Boutton de Menu sur port 4
 -Boutton FX sur port 3
 -Boutton de Trig IN sur port 6
 */
//cablage du bouton poussoir
//...........................

// un resistor de 2.2k relie le +5V au pin D6 via le switch du jack de Trig


//***********************************************************************************************************************************************
//**
//**                                                           BIBLIOTHEQUES
//**
//***********************************************************************************************************************************************

//attention les bibliothèque doivent être installées sur l'ordinateur hôte

//permet l'utilisation d'une télévision, écran LCD couleur.....
#include <TVout.h>
#include <fontALL.h>

//  permet la lecture des type de variable classique uint8_t et le reste
#include <stdint.h>

//permet d'utiliser l'EEPROM
#include <EEPROM.h>

//le logo d'initialisation + les Bitmaps d'animations
#include "LOGORAZ.h"
#include "LOGOVECTOR.h"
#include "cyber_state.h"
#include "kanji_bitmaps.h"  // SPIKE: 源 and 孤独死 from Noto (OFL)  // SPIKE: the cyberpunk patterns' state

//***********************************************************************************************************************************************
//**
//**                                                     VARIABLES GLOBALES
//**
//***********************************************************************************************************************************************

//input pins     
const uint8_t inputPin = 0; // Le numero de la pin analo d'entrée CV
//const uint8_t scalePin = 2; // Le numero de la pin du boutton de scale utilisé aussi pour faire défiler le menu textuel, enlevé pour DU et Vector
const uint8_t samplePin = 3; // Le numero de la pin du boutton de sample urilisé aussi pour valider le choix du sous programme dans le menu textuel
const uint8_t menuPin = 4; //le numéro du pin pour la selection dans le menu
const uint8_t trigIn = 6; //le numéro du pin pour l'entrée Trig

// SPIKE: button wiring. The FR4 code reads a pressed button as HIGH (INPUT, resistor on the board);
// the 26' reads it as LOW (INPUT_PULLUP). Set FR4_BUTTONS to 0 for 26'-style buttons.
#define FR4_BUTTONS 1

// SPIKE 2026-12-21: the last pattern in the menu (MENU wraps back to 0 after it)
#define MENU_LAST 11

#if FR4_BUTTONS
#define BTN_DOWN HIGH
#define BTN_MODE INPUT
#else
#define BTN_DOWN LOW
#define BTN_MODE INPUT_PULLUP
#endif

//pour les boutons poussoirs
uint8_t variable_couleur = 0 ;     
uint8_t memoireBoutonCouleur=0;
uint8_t fm_BoutonCouleur=0;
//
int modeVector = 0; // pour le switch case de Vector
int valVector = 0; // Pin 13 HIGH/LOW Status
int butStateVector = 0; // Last Button State
int modeStateVector = 0; // Last Mode State

//Pour l'oscilloscope
// SPIKE 2026-12-21: the old oscilloscope's settings (graph offsets, scale, sampleSize, timing) removed with it.
const int graphWidth = 102;      // readings per sweep (lectureADC and the oscilloscope)

int minValue, maxValue, avgValue; // avgValue: the CV, 0..1023. min/maxValue: the oscilloscope's auto-fit range

uint8_t data[graphWidth];   // SPIKE 2026-12-21: was int; readings kept as 0..255 (ADC >> 2), frees 102 bytes of RAM
// uint8_t dispY[graphWidth];  SPIKE 2026-12-20: removed (102 bytes of RAM); the oscilloscope clears the screen every time anyway

// pour la gestion de la bibliothèque TVout
TVout TV;


//pour le timer 0
//compteur principal ct comme compteur timer, sur DU passé de uint16_t à uint8_t
uint8_t ct0 ;
uint8_t ct1 ;
uint8_t ct2 ;
uint8_t ct3 ;
uint8_t ct4 ;
uint8_t ct5 ;
uint8_t ct6 ;
uint8_t ct7 ;

//compteur relair cr
uint8_t cr0 ;
uint8_t cr1 ;
uint8_t cr2 ;
uint8_t cr3 ;
uint8_t cr4 ;
uint8_t cr5 ;
uint8_t cr6 ;
uint8_t cr7 ;

//commutateur des compteur relais
//intervient en ISR et en loop
uint8_t commutateurCompteur=0;

//permet une gestion du defilement des lignes
uint8_t ecart;

//compteur en timer0 à la fréquence réelle
uint16_t compteurISRglobal ;

// SPIKE 2026-12-20: countdown (61 Hz ticks) for the pattern number shown after a MENU press
volatile uint8_t numFrames = 0;

uint8_t blackScreen;         // variable for reading the Trig Input status //************************************


  volatile int x1 = 0;  //Volatile pour Pattern Vecteur Y
  volatile int y1 = 0;
  volatile int x2 = 0;
  volatile int y2 = 0;


//***********************************************************************************************************************************************
//**
//**                                                    INITIALISATION
//**
//***********************************************************************************************************************************************

void setup()
{
  //    TIMER 0  61Hz
  //......................

  cli();//stop interrupts

  TCCR0A = 0;// set entire TCCR2A register to 0
  TCCR0B = 0;// same for TCCR2B
  TCNT0  = 0;//initialize counter value to 0
  // set compare match register for 2khz increments
  OCR0A = 255;// = (must be <256)
  // turn on CTC mode
  TCCR0A |= (1 << WGM01);
  // Set CS10 and CS12 bits for 1024 prescaler
  TCCR0B |= (1 << CS12) | (1 << CS10);  
  // enable timer compare interrupt
  TIMSK0 |= (1 << OCIE0A);

  //f=arduino clock sppeed/ ( prescaler * (compar match register +1) ) = 61.0351Hz
  
  //pour les boutons poussoirs 
  //pinMode(scalePin, INPUT);               // Initialize la pin du boutton comme une entree, enlevé pour DU et Vector
// Boutons tactiles normalement ouverts, câblés entre la pin et GND.
// Repos = HIGH ; appui = LOW.
pinMode(samplePin, BTN_MODE);
pinMode(menuPin, BTN_MODE);

// Entrée Eurorack inchangée : ne pas activer son pull-up ici.
pinMode(trigIn, INPUT);

  //initialisation de la bibliothèque TV: NTSC ou PAL
  // TV.begin(PAL,120,96);

  TV.begin(NTSC,120,96);                                     //°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°Reso changée NTSC 120,96

  intro(); //Appelle de la fonction ""intro"                                                                                            °°°INTRO°°°

  //pour l'oscilloscope sur DU fonction cleargraph et drawscale enlevé. Cleargraph remplacé par fonction blackscreen du debug switch

  //selection du pattern de démarrage en EEPROM
  variable_couleur = EEPROM.read(0);
  if (digitalRead(menuPin) == BTN_DOWN) variable_couleur = 0;  // SPIKE: MENU held at power-up = start on pattern 0
  numFrames = 75; // SPIKE: show which pattern it starts on

   //ou par choix programmé:
 //variable_couleur=0; //permet de démarrer ou on veut dans le switch case °°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°

  //mise ne route TIMER 0
  sei();

}


//***********************************************************************************************************************************************
//**
//**                                                    INITIALISATION DE L OSCILLOSCOPE
//**
//**                                 **********     OSCILLOSCOPE       fonction secondaire      **********
//**
//**
//***********************************************************************************************************************************************



//..............................................................................
// Credit: initADC, readFast and waitFor come from "TVout-Oscilloscope v1.1", (c) Juerg Wullschleger 2011,
// http://creativecommons.org/licenses/by/3.0/ (fast analog reading based on code by Anatoly Kuzmenko). Modified here.
//                                  initADC
void initADC(int speed)
{
  // speed == 1: normal analogread.
  // speed in [-4,0]: faster (-4 is the fastest)

  ADCSRA = 0x87; //default
  if ( speed >= 1 ) ADCSRA = 0x87;   // turn on adc, freq  = 1/128,  125 kHz. 
  if ( speed == 0 ) ADCSRA = 0x86;   // turn on adc, freq  = 1/64,   250 kHz. 
  if ( speed == -1 ) ADCSRA = 0x85;   // turn on adc, freq  = 1/32,   500 kHz. 
  if ( speed == -2 ) ADCSRA = 0x84;   // turn on adc, freq  = 1/16 ,    1 MHz. 
  if ( speed == -3 ) ADCSRA = 0x83;   // turn on adc, freq  = 1/8,      2 MHz. 
  if ( speed == -4 ) ADCSRA = 0x82;   // turn on adc, freq  = 1/4,      4 MHz. 
  // does not seem to work:
  // if ( speed == -5 ) ADCSRA = 0x81;   // turn on adc, freq  = 1/2,      8 MHz.  

  ADMUX = 0x40;
  ADCSRA |= (1<<ADSC);
  while(!(ADCSRA & 0x10));
}

//..............................................................................
//                                    resetADC
void resetADC()
{
  ADCSRA = 0x00;
}

//..............................................................................
//                                 readFast
void readFast(int speed)
{
  // fills array with data on analog-pin 0.
  // speed >= 1: sample "speed" times and take the adverage.
  // speed in [-4,0]: read faster (-4 is the fastest)

  uint8_t * data_ptr = data; // pointer to array (SPIKE: 8-bit now)

  volatile char i = graphWidth; // iterator in array, init with array size
  volatile int val = 0, sum;

  initADC(speed);

  // (SPIKE: startTime removed)
  if(speed > 1){
    ADCSRA |= (1<<ADSC); // start reading the first value
    do{
      sum = 0;
      for(int j=0; j<speed; j++){
        while(!(ADCSRA & 0x10)); // wait for output
        val = ADCL;  // read out low data bits
        val += (ADCH << 8); // read out high data bits
        ADCSRA |= (1<<ADSC); // already start reading the next value for more speed
        sum += val;
      }
      *data_ptr++ = (sum / speed) >> 2;
    }
    while(--i);
  }
  else{
    ADCSRA |= (1<<ADSC); // start reading the first value
    do{
      while(!(ADCSRA & 0x10));
      val = ADCL;
      val += (ADCH << 8);
      ADCSRA |= (1<<ADSC); // already start reading the next value for more speed
      *data_ptr++ = val >> 2;
    }
    while(--i);
  }
  resetADC();
}

//..............................................................................
//                                       waitFor
void waitFor(int speed, int threshold)
{
  volatile int val = 0;

  initADC(speed);

  boolean wasLow = false;
  ADCSRA |= (1<<ADSC); // start reading first value
  for(int w=0 ; w<400 ; w++){
    while(!(ADCSRA & 0x10));
    val = ADCL;
    val += (ADCH << 8);
    ADCSRA |= (1<<ADSC); // already start reading next value for more speed
    if(val < threshold){
      wasLow = true;
    }
    else if((val > threshold) && wasLow){
      break;
    }
  }
  resetADC();
}












//..............................................................................                        
//                           PAS DANS UNE FONCTION
//                   lecture de bouton poussoir archaïque




//***********************************************************************************************************************************************
//**
//**                                                    TIMER 0
//**
//***********************************************************************************************************************************************


ISR(TIMER0_COMPA_vect)
{

  //    rappel variables globales
  //.................................
  //détermine l'écartement entre les différente ligne 
  //max = 10
  //mini = 7
  //c'est un uint8_t    "ecart"
  // en uint16 compteurISRglobal


  //  variables locales
  //..........................
  static uint8_t ISRcompteur ;
  ISRcompteur ++;
  const uint8_t compareMatchRegister = 2; 



  //pour une autres fonction d'affichage
  //.......................................
  compteurISRglobal ++ ;
  if (numFrames) numFrames-- ; // SPIKE: pattern number countdown


  //   DIVISION DE FREQUENCE  
  //.................................
  //ici on virtualise le timer en implémentant un timer dans le timer.... :)

  if (ISRcompteur >  compareMatchRegister )
  {
    //A partir de là tout est virtualisé !!    :)
    // differents compteur sur timer 0
    //ct0 est le compteur "maitre" c'est de lui que viennent les autres compteurs
    ct0 ++ ;

    //          explications
    //........................................

    //il y a 2 groupes de compteurs, u ngroupe principal et un groupe de relais
    //le groupe principal est composé de 8 compteurs ct0 à ct7 (ct comme compteur timer)
    //ceux ci démarrre à interval régulier "ecart"
    //ces  compteurs sont remis à "0" quand le premier atteint la reinitialisation du Compteur "reInitialisation"

    //le groupe de relai est composé de compteurs; il servent à combler les "trous" laissés par la remise à zero des compteur du groupe principal
    //ils commence quand le "commutateurCompteur" passe à "1"
    //ils sont reinitialisé quand le dernier compteur atteint le "reInitialisation"  
    //ils sont synchronisés au groupe principal quand démarre le un compteur principal  
    //ils sont nommés cr (cr comme compteur relais) 

    //  l'initialisation des compteur principaux et compteur relais pilote
    //......................................................................
    if (ct0 > ecart*1)
    {
      ct1 ++;

    }
    if (ct0 > ecart*2)
    {
      ct2 ++;

    }
    if (ct0 > ecart*3)
    {
      ct3 ++;  

    }
    if (ct0 > ecart*3)
    {
      ct4 ++;  

    }
    if (ct0 > ecart*4)
    {
      ct5 ++; 
      commutateurCompteur=1;  
    }
    if (ct0 > ecart*5)
    {
      ct6 ++; 

    }
    if (ct0 > ecart*6)
    {
      ct7 ++; 

    } 

    //  l'initialisation des compteur  relais pilote
    //....................................................
    if (1 == commutateurCompteur)
    {
      cr0 ++;
    }
    if (cr0 > ecart*1)
    {
      cr1 ++;
    }
    if (cr0 > ecart*2)
    {
      cr2 ++;
    }
    if (cr0 > ecart*3)
    {
      cr3 ++;
    }
    if (cr0 > ecart*4)
    {
      cr4 ++;
    }
    if (cr0 > ecart*5)
    {
      cr5 ++;
    }

    // ré initialisation des variables
    //...................................

    //il faut reajuster le delai minimal lorsque l'on touche à l'"ecart" entre les lignes 
    //c'est la raison pour laquelle on multiple ecart par 4 avec "ecart<<2"
    //on ne peut dépasser une valeur maximal sinon les ligne viennent de tout en haut de l'écran
    //par calcul on obtient le mini  ctx*ctx/32=40 quand y=90

    const uint8_t reInitialisation =  ( ( ecart << 2 ) + 44 );

    if (ct0 >=   reInitialisation  )
    {
      ct0=0;  
      ct1=0;
      ct2=0;
      ct3=0;  
      ct4=0;
      ct5=0;
    }

    if ( ( cr0 >= reInitialisation )   )
    {
      cr0=0; 
      cr1=0;
      cr2=0;
      cr3=0;
      cr4=0;
      cr5=0;
      commutateurCompteur=0; 
    }

    //remise à zero du compteur 60Hz
    ISRcompteur = 0;

  }
}




//***********************************************************************************************************************************************
//**
//**                                                    PROGRAMME PRINCIPAL
//**
//***********************************************************************************************************************************************

void loop()
{
  // Lecture du bouton MENU à chaque boucle.
  BoutonPoussoir();

  // SPIKE 2026-12-21: the CYBERPUNK set (mock-ups/cyberpunk_module.html). Nothing from the 26'.
  switch(variable_couleur)
  {
    case 0:  cyberspace();       break;   // card 2
    case 1:  optic();            break;   // card 3
    case 2:  terminal();         break;   // card 4
    case 3:  network();          break;   // card 5
    case 4:  circuitBoard();     break;   // card 6
    case 5:  radarScope();       break;   // card 7
    case 6:  orbitGlobe();       break;   // card 8
    case 7:  tunnel();           break;   // card F
    case 8:  iceBreaker();       break;   // card 9
    case 9:  signalIntercept();  break;   // card 12
    case 10: origin();           break;   // card 13 源
    case 11: kodokushi();        break;   // card 14 孤独死

    default:
      // Pas normal, on repart au début
      variable_couleur = 0;
  }
}

// SPIKE 2026-12-20: the pattern number in the top-left corner for about 1.2 s after MENU, then erased.
// Drawn pixel by pixel from a tiny 3x5 font (TVout's print used too much of the Nano's little stack and
// killed the video). Each digit = 15 bits, rows top to bottom, 3 bits a row (bit 2 = left pixel).
// SPIKE 2026-12-21: the same table, now with A-F, > and # after the digits (the cyberpunk patterns' hex text)
const uint16_t font3x5[26] PROGMEM = {
  0x7B6F, 0x2C97, 0x73E7, 0x72CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF,   // 0-9
  0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4,                                   // A-F
  0x4454, 0x5F7D,                                                                   // > #
  0x5A92, 0x6BAD, 0x6BA4, 0x5B6F, 0x5FED, 0x5BAD, 0x388E, 0x2E93    // Y R P U N K S t (the startup line)
};
// SPIKE 2026-12-21: the startup line, typed in above the logo, 2x size: CYB3RPUNK StP (255 = space)
const uint8_t startupLine[13] PROGMEM = { 12, 18, 11, 3, 19, 20, 21, 22, 23, 255, 24, 25, 20 };
#define G_PROMPT 16
#define G_HASH 17

void drawDigit3x5(uint8_t x, uint8_t d)
{
  const uint16_t bits = pgm_read_word(&font3x5[d]);
  for (uint8_t i = 0; i < 15; i++)
  {
    if (bits & (0x4000 >> i)) TV.set_pixel(x + (i % 3), 1 + (i / 3), 1);
  }
}

void showPatternNumber()
{
  static boolean shown = false;
  if (numFrames)
  {
    TV.draw_rect(0, 0, 9, 6, 0, 0); // a black box behind it
    if (variable_couleur >= 10) drawDigit3x5(1, variable_couleur / 10);
    drawDigit3x5(5, variable_couleur % 10);
    shown = true;
  }
  else if (shown)
  {
    TV.draw_rect(0, 0, 9, 6, 0, 0); // time's up: erase it
    shown = false;
  }
}


//************************************************************************************************************************************************************************************************
//**
//**                                                    LOGICIELS SECONDAIRES
//**
//************************************************************************************************************************************************************************************************





//****************************************************BASIC: INTRO + OSCILLOSCPE*******************************************************************
//*************************************************************************************************************************************

//                                          "intro" fait descendre TVOlogo, rangé dans le void loop. NB: Le bitmap nommé Vector affiche FR-4 dans le kit de Telewizor FR-4
//.........................................................................................................................................
//******************************************************************************************************************************************

void intro() {
  unsigned char w,l,wb;
  int index;
  w = pgm_read_byte(LOGORAZ);
  l = pgm_read_byte(LOGORAZ+1);


  if (w&7)
    wb = w/8 + 1;
  else
    wb = w/8;
  index = wb*(l-1) + 2;
  for ( unsigned char i = 1; i < l; i++ ) {
    TV.bitmap((TV.hres() - w)/2,0,LOGORAZ,index,w,i);
    index-= wb;

    TV.delay_frame(2);   // SPIKE 2026-12-21: was 5 (the draw-in now ~1 s instead of ~2.6 s)
  }
  for (unsigned char i = 0; i < (TV.vres() - l)/2; i++) {
    TV.bitmap((TV.hres() - w)/2,i,LOGORAZ);

    TV.delay_frame(5); //              Descente Logo

  }

  for (uint8_t k = 0; k < 13; k++)                               // SPIKE: CYB3RPUNK StP types itself in above the logo
  {
    const uint8_t g = pgm_read_byte(&startupLine[k]);
    if (g != 255)
    {
      const uint16_t bits = pgm_read_word(&font3x5[g]);
      for (uint8_t i = 0; i < 15; i++) if (bits & (0x4000 >> i)) fillB(8 + k * 8 + (i % 3) * 2, 11 + (i / 3) * 2, 2, 2, 1);
    }
    TV.delay_frame(5);
  }
  TV.delay_frame(100);


 TV.bitmap(7,60,LOGOVECTOR);

  TV.delay_frame(200);

  TV.clear_screen();
}


void BoutonPoussoir()
{
  const uint8_t lectureBPcouleur = digitalRead(menuPin);

  // INPUT_PULLUP :
  // LOW = bouton appuyé
  // HIGH = bouton relâché

  if ((memoireBoutonCouleur == LOW) && (lectureBPcouleur == BTN_DOWN))
  {
    // Premier passage pendant l’appui.
    memoireBoutonCouleur = HIGH;
    fm_BoutonCouleur = HIGH;
  }
  else if (lectureBPcouleur != BTN_DOWN)
  {
    // Bouton relâché : réarmement.
    memoireBoutonCouleur = LOW;
    fm_BoutonCouleur = LOW;
  }
  else if (memoireBoutonCouleur == HIGH)
  {
    // Bouton toujours maintenu : pas de nouvel incrément.
    fm_BoutonCouleur = LOW;
  }

  if (fm_BoutonCouleur == HIGH)
  {
    variable_couleur++;

    if (variable_couleur > MENU_LAST) // SPIKE: the last pattern's number
    {
      variable_couleur = 0;
    }

    numFrames = 75; // SPIKE: show the pattern number for about 1.2 s

    if (EEPROM.read(0) != variable_couleur)
    {
      EEPROM.write(0, variable_couleur);
    }
  }
}





//                                                        IMPLEMENTATION ADC
//                                                  renvoie "avgValue" de 0 à 1023 
//.........................................................................................................................................
//******************************************************************************************************************************************



void lectureADC()
{
  // SPIKE 2026-12-21: slimmed down. Every pattern only uses avgValue (0..1023): the average of 102 quick readings
  // at CV IN, taken exactly as before (readFast at the fastest ADC speed). The old timing, min/max and slow-timebase
  // code belonged to the old oscilloscope and is gone.
  readFast(-4);
  uint16_t sum = 0;                                   // 102 x 255 = 26010: fits
  for (uint8_t i = 0; i < graphWidth; i++) sum += data[i];
  avgValue = (int)(((uint32_t)sum << 2) / graphWidth);
}

// the CV as Brett1 read it on the 26': 0..63
uint8_t brettCV()
{
  lectureADC();
  return (uint8_t)(avgValue >> 4);
}

uint16_t rnd16State = 0xBEEF;
uint8_t rnd8()                                               // quick random (random() is slow)
{
  rnd16State ^= rnd16State << 7; rnd16State ^= rnd16State >> 9; rnd16State ^= rnd16State << 8;
  return (uint8_t)rnd16State;
}

uint8_t cvSpan(uint8_t v)                                    // 0..28 from the CV, as in landing
{
  return (v < 26) ? 0 : (v > 54) ? 28 : v - 26;
}

// SPIKE 2026-12-21: SHARED SCRATCH MEMORY. Only one pattern runs at a time, so the patterns that need memory share
// this one block instead of each keeping its own (RAM is the Nano's tightest limit). Every pattern that uses it
// calls scratchFresh() each frame: it is true on the pattern's first frame after a switch, to set its part up again.
uint8_t scratch[144];  // 144: ICE breaker (32 debris x 4 + 12) is the biggest user
uint8_t scratchOwner = 255;
uint8_t fxInverted = 0;                                        // (fxHold's: is the picture inverted right now)
boolean scratchFresh()
{
  if (scratchOwner == variable_couleur) return false;
  scratchOwner = variable_couleur;
  fxInverted = 0;                                              // SPIKE: a new pattern starts the right way round
  return true;
}

// shared by the new patterns (only one runs at a time):
// trigEvent: true on a rising edge at TRIG IN; with no trig for 1 s, true every `every` calls by itself
uint8_t evLast = HIGH;
uint8_t lastFr = 0;                                            // the video frame of the last picture
uint16_t evIdle = 0;
boolean trigEvent(uint16_t every)
{
  const uint8_t t = digitalRead(trigIn);
  const boolean edge = (t == HIGH && evLast == LOW);
  evLast = t;
  if (edge) { evIdle = 0; return true; }
  // SPIKE 2026-12-22: counts video frames (60 a second), not pictures, so a heavy pattern's own events don't come late.
  // At most 30 at once (after FX or a switch).
  uint8_t el = (uint8_t)display.frames - lastFr; lastFr += el;
  evIdle += el > 30 ? 30 : el;
  if (evIdle >= 60 + every) { evIdle = 60; return true; }
  return false;
}
// fxHold: FX held = the picture inverted and paused (returns true while held: the pattern then does nothing)
boolean fxHold()
{
  if (digitalRead(samplePin) == BTN_DOWN) { if (!fxInverted) { TV.invert(); fxInverted = 1; } return true; }
  if (fxInverted) { TV.invert(); fxInverted = 0; }
  return false;
}
// a 64-step sine, -127..127 (one full turn)
const int8_t sin64[64] PROGMEM = {
  0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127, 126, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
  0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122, -125, -126, -127, -126, -125, -122, -117, -112, -106, -98, -90, -81, -71, -60, -49, -37, -25, -12
};
inline int8_t sinT(uint8_t i) { return (int8_t)pgm_read_byte(&sin64[i & 63]); }

//************************************************************************************************************************************************************************************************
//**
//**                    SPIKE 2026-12-21: CYBERPUNK MODULE PATTERNS   (mock-ups/cyberpunk_module.html)
//**
//**  Every pattern: CV 26..54 (SPIKE's LFO range) = the whole range. Trig = an event (rising edge); with nothing
//**  in trig, each one makes its own events. FX held = the picture inverted and paused (fxHold).
//**  Memory: each pattern keeps its state in the shared scratch block (set up again by scratchFresh()).
//**  Drawing: everything goes through px / ln / lnDot / fillB / ellArc, which never draw off the 120x96 screen
//**  (TVout's own line only checks x > 120 and y > 96, so x = 120 or y = 96 would already write past the screen).
//**
//************************************************************************************************************************************************************************************************

// ---------- drawing helpers, all clipped to the screen ----------
inline void px(int16_t x, int16_t y, uint8_t c) { if ((uint16_t)x < 120 && (uint16_t)y < 96) TV.set_pixel(x, y, c); }

uint8_t outCode(int16_t x, int16_t y) { return (x < 0) | ((x > 119) << 1) | ((y < 0) << 2) | ((y > 95) << 3); }

// a straight line, cut to the screen first (Cohen-Sutherland), then drawn by TVout
void ln(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c)
{
  uint8_t a = outCode(x0, y0), b = outCode(x1, y1);
  while (a | b)
  {
    if (a & b) return;                                   // all of it off screen
    const uint8_t o = a ? a : b;
    int16_t x, y;
    if (o & 8)      { x = x0 + (int32_t)(x1 - x0) * (95 - y0) / (y1 - y0); y = 95; }
    else if (o & 4) { x = x0 + (int32_t)(x1 - x0) * (0 - y0) / (y1 - y0);  y = 0; }
    else if (o & 2) { y = y0 + (int32_t)(y1 - y0) * (119 - x0) / (x1 - x0); x = 119; }
    else            { y = y0 + (int32_t)(y1 - y0) * (0 - x0) / (x1 - x0);   x = 0; }
    if (o == a) { x0 = x; y0 = y; a = outCode(x0, y0); } else { x1 = x; y1 = y; b = outCode(x1, y1); }
  }
  TV.draw_line(x0, y0, x1, y1, c);
}

// a dotted line: every other pixel
void lnDot(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint8_t c)
{
  const int16_t dx = abs(x1 - x0), dy = -abs(y1 - y0);
  const int8_t sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1;
  int16_t e = dx + dy;
  for (uint8_t n = 0; ; n++)
  {
    if (!(n & 1)) px(x0, y0, c);
    if (x0 == x1 && y0 == y1) return;
    const int16_t e2 = 2 * e;
    if (e2 >= dy) { e += dy; x0 += sx; }
    if (e2 <= dx) { e += dx; y0 += sy; }
  }
}

// a filled box, w x h pixels
void fillB(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c)
{
  if (x < 0) { w += x; x = 0; }
  if (y < 0) { h += y; y = 0; }
  if (x + w > 120) w = 120 - x;
  if (y + h > 96) h = 96 - y;
  if (w <= 0 || h <= 0) return;
  for (int16_t j = 0; j < h; j++) TV.draw_row(y + j, x, x + w - 1, c);
}

// an outlined box, w x h pixels
void boxB(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c)
{
  ln(x, y, x + w - 1, y, c); ln(x, y + h - 1, x + w - 1, y + h - 1, c);
  ln(x, y, x, y + h - 1, c); ln(x + w - 1, y, x + w - 1, y + h - 1, c);
}

// sine with 16384 steps a turn (sin64 with the steps in between filled in): -127..127
int16_t sinP(uint16_t ph)
{
  ph &= 16383;
  const uint8_t i = ph >> 8, f = ph & 255;
  const int16_t a = sinT(i), b = sinT(i + 1);
  return a + (((b - a) * (int16_t)f) >> 8);
}
inline int16_t cosP(uint16_t ph) { return sinP(ph + 4096); }

// an ellipse (or part of one) as n straight pieces, from angle a0 over span (16384 = a whole turn).
// dash > 0: only the pieces with (k % dash) < dash / 2 are drawn.
void ellArc(int16_t cx, int16_t cy, int16_t rx, int16_t ry, uint16_t a0, uint16_t span, uint8_t n, uint8_t dash, uint8_t c)
{
  int16_t ox = cx + (cosP(a0) * rx) / 127, oy = cy + (sinP(a0) * ry) / 127;
  for (uint8_t k = 1; k <= n; k++)
  {
    const uint16_t a = a0 + (uint32_t)span * k / n;
    const int16_t x = cx + (cosP(a) * rx) / 127, y = cy + (sinP(a) * ry) / 127;
    if (!dash || (k % dash) < dash / 2) ln(ox, oy, x, y, c);
    ox = x; oy = y;
  }
}

// four corner brackets round a w x h box, each arm L pixels
void brackets(int16_t x, int16_t y, int16_t w, int16_t h, int16_t L, uint8_t c)
{
  const int16_t r = x + w - 1, b = y + h - 1;
  ln(x, y, x + L, y, c); ln(x, y, x, y + L, c); ln(r, y, r - L, y, c); ln(r, y, r, y + L, c);
  ln(x, b, x + L, b, c); ln(x, b, x, b - L, c); ln(r, b, r - L, b, c); ln(r, b, r, b - L, c);
}

// the 3x5 font (font3x5, with the menu number's digits): 0-9, A-F, then > and #
void glyph(int16_t x, int16_t y, uint8_t g)
{
  const uint16_t bits = pgm_read_word(&font3x5[g]);
  for (uint8_t i = 0; i < 15; i++) if (bits & (0x4000 >> i)) px(x + i % 3, y + i / 3, 1);
}
void hexOut(int16_t x, int16_t y, uint16_t v, uint8_t n)   // n hex digits, 4 px apart
{
  for (uint8_t i = 0; i < n; i++) glyph(x + 4 * i, y, (v >> (4 * (n - 1 - i))) & 15);
}

uint8_t cvS() { return cvSpan(brettCV()); }               // the CV, 0..28 over SPIKE's LFO range

#define FX_PAUSE  if (fxHold()) { TV.delay_frame(1); return; }


//                                                     CYBERSPACE (card 2)
//  The grid rushing towards you to the horizon, an octahedron turning above it inside a dashed ICE ring.
//  CV = flying speed. Trig = 3 data packets shoot down the lanes and the construct is kicked round (~every 12 s alone).
//  Scratch: grid phase, turn, kick, 6 packets (lane, how far 0..1023).
//.........................................................................................................................................
const int8_t octaV[6][3] PROGMEM = { {0, -90, 0}, {0, 90, 0}, {-64, 0, -64}, {64, 0, -64}, {64, 0, 64}, {-64, 0, 64} };
const uint8_t octaE[12][2] PROGMEM = { {0,2}, {0,3}, {0,4}, {0,5}, {1,2}, {1,3}, {1,4}, {1,5}, {2,3}, {3,4}, {4,5}, {5,2} };

void cyberspace()
{
  CyberspaceS &S = *(CyberspaceS*)scratch;
  if (scratchFresh()) { S.ph = 0; S.a = 0; S.kick = 0; for (uint8_t i = 0; i < 6; i++) S.f[i] = 0xFFFF; }
  FX_PAUSE
  if (trigEvent(720))
  {
    S.kick = 520;
    uint8_t put = 0;
    for (uint8_t i = 0; i < 6 && put < 3; i++) if (S.f[i] == 0xFFFF) { S.f[i] = 0; S.lane[i] = (int8_t)(rnd8() % 9) - 4; put++; }
  }
  const uint8_t s = cvS();
  S.ph += 330 + s * 94;
  S.kick = (uint32_t)S.kick * 61 / 64;
  S.a += 39 + S.kick;
  for (uint8_t i = 0; i < 6; i++) if (S.f[i] != 0xFFFF) { S.f[i] += 10 + (S.f[i] * 41UL) / 1024; if (S.f[i] >= 1024) S.f[i] = 0xFFFF; }

  TV.delay_frame(1);
  TV.clear_screen();
  TV.draw_row(44, 0, 119, 1);                                    // the horizon
  const uint8_t p8 = S.ph >> 8;
  for (uint8_t i = 0; i < 7; i++)                                // lines coming towards you
  {
    const int16_t d = (int16_t)(i + 1) * 256 - p8;
    if (d <= 0) continue;
    const uint32_t y = 48 + 6291456UL / ((uint32_t)d * d + 65536UL);   // 48 + 96 / (d^2 + 1)
    if (y < 96) TV.draw_row(y, 0, 119, 1);
  }
  for (int8_t k = -4; k <= 4; k++) ln(60 + k * 4, 44, 60 + k * 40, 95, 1);   // lanes
  for (uint8_t i = 0; i < 6; i++) if (S.f[i] != 0xFFFF)          // packets
  {
    const int16_t x = 60 + S.lane[i] * (4 + (int16_t)((36UL * S.f[i]) >> 10)), y = 44 + ((51UL * S.f[i]) >> 10);
    fillB(x - 1, y - 1, 3, 3, 1);
  }
  const int16_t c = cosP(S.a), sn = sinP(S.a);                   // the octahedron
  uint8_t sx[6], sy[6];
  for (uint8_t v = 0; v < 6; v++)
  {
    const int16_t x = (int8_t)pgm_read_byte(&octaV[v][0]), y = (int8_t)pgm_read_byte(&octaV[v][1]), z = (int8_t)pgm_read_byte(&octaV[v][2]);
    const int16_t X = (x * c - z * sn) / 127, Z = (x * sn + z * c) / 127;
    const int16_t dd = 1280 + 3 * Z;
    sx[v] = 60 + (X * 260L) / dd; sy[v] = 24 + (y * 260L) / dd;
  }
  for (uint8_t e = 0; e < 12; e++) { const uint8_t i = pgm_read_byte(&octaE[e][0]), j = pgm_read_byte(&octaE[e][1]); ln(sx[i], sy[i], sx[j], sy[j], 1); }
  ellArc(60, 26, 28, 6, S.a >> 1, 16384, 40, 6, 1);                // the ICE ring, dashed, turning
  showPatternNumber();
}


//                                                     OPTIC (card 3)
//  An android's eye: tick ring, two turning arcs, an aperture (a hexagon with blades), corner reticles and a small
//  live trace of the CV. CV = the aperture. Trig = a target lock: brackets close in on a spot and blink (~every 20 s).
//  Scratch: turn, lock x / y / size x4 (0 = none), 28 CV readings, a frame toggle.
//.........................................................................................................................................

// SPIKE 2026-12-21 (rack: "very blinky"): no more clearing the screen. Each frame the moving parts are drawn
// again in black where they were, the still parts redrawn (they may have been cut), then the moving parts drawn
// where they are now: every pixel that stays lit stays lit, so nothing blinks.
void opticStill()
{
  const int16_t cx = 60, cy = 46;
  for (uint8_t k = 0; k < 36; k++)                               // the tick ring
  {
    const uint16_t a = (uint32_t)k * 16384 / 36;
    const int16_t r1 = (k % 3) ? 33 : 31, c = cosP(a), sn = sinP(a);
    ln(cx + c * r1 / 127, cy + sn * r1 / 127, cx + c * 35 / 127, cy + sn * 35 / 127, 1);
  }
  TV.draw_circle(cx, cy, 26, 1);                                 // 34..86 x 20..72: on screen
  TV.draw_row(cy, cx - 46, cx - 38, 1); TV.draw_row(cy, cx + 38, cx + 46, 1);
  brackets(18, 6, 84, 82, 5, 1);
}

void opticMoving(OpticS &S, uint8_t c)                           // c = 1 draws them, c = 0 takes them off
{
  const int16_t cx = 60, cy = 46;
  ellArc(cx, cy, 40, 40, S.t, 4172, 20, 0, c);                   // arcs: 1.6 and 1.0 radians
  ellArc(cx, cy, 40, 40, S.t + 8192, 2608, 14, 0, c);
  const uint16_t rot = S.t >> 1;                                 // the aperture
  int16_t ox = 0, oy = 0;
  for (uint8_t k = 0; k <= 6; k++)
  {
    const uint16_t a = rot + (uint16_t)k * 2731;
    const int16_t x = cx + cosP(a) * S.ap / 127, y = cy + sinP(a) * S.ap / 127;
    if (k) ln(ox, oy, x, y, c);
    if (k < 6) ln(x, y, cx + cosP(a + 1565) * 26 / 127, cy + sinP(a + 1565) * 26 / 127, c);
    ox = x; oy = y;
  }
  if (S.lockOn) { const uint8_t L = S.ls4 >> 2; brackets(S.lx, S.ly, L, L, 3, c); }
  for (uint8_t i = 1; i < 28; i++) ln(1 + (i - 1) * 6 / 5, 92 - S.h[i - 1] * 10 / 28, 1 + i * 6 / 5, 92 - S.h[i] * 10 / 28, c);
}

void optic()
{
  OpticS &S = *(OpticS*)scratch;
  const uint8_t s = cvS();
  if (scratchFresh())
  {
    S.t = 0; S.ls4 = 0; S.odd = 0; S.lockOn = 0; S.ap = 5 + s * 15 / 28;
    for (uint8_t i = 0; i < 28; i++) S.h[i] = s;
    TV.delay_frame(1); TV.clear_screen(); opticStill(); opticMoving(S, 1);
  }
  FX_PAUSE
  const boolean lock = trigEvent(1200);
  TV.delay_frame(1);
  opticMoving(S, 0);                                             // off where they were
  S.t += 39;
  if ((S.odd ^= 1)) { memmove(S.h, S.h + 1, 27); S.h[27] = s; }
  if (lock) { S.lx = 6 + rnd8() % 90; S.ly = 6 + rnd8() % 70; S.ls4 = 88; }
  if (S.ls4 > 36) S.ls4 -= 3;
  S.ap = 5 + s * 15 / 28;
  S.lockOn = S.ls4 && (S.ls4 > 36 || (display.frames & 8));
  opticMoving(S, 1);                                             // on where they are now
  opticStill();
  showPatternNumber();
}


//                                                     TERMINAL (card 4)
//  Lines of hex type themselves in after a > prompt, in two columns of 8 digits (left, then right), with a blinking
//  block cursor; the screen scrolls up when full. Top left: the address, +0010 a line (hex dump style).
//  CV = typing speed. Trig = the line finishes at once and the screen tears sideways for a moment (~every 5 s).
//  The text lives on the screen itself (no copy): scrolling is TV.shift. The tear rotates bands of screen bytes for
//  one frame and puts them back the next. Scratch: row, column, timers, address, the tear's bands.
//.........................................................................................................................................

int16_t termX(uint8_t col) { return col < 8 ? 6 + col * 4 : (col < 16 ? 66 + (col - 8) * 4 : 98); }

void termHeader(uint16_t addr)
{
  fillB(0, 0, 120, 9, 0);
  TV.draw_row(6, 0, 119, 1);
  hexOut(2, 0, addr, 4);
  glyph(100, 0, rnd8() & 15); glyph(104, 0, 7); glyph(108, 0, 7);
}

void rotRow(uint8_t y, int8_t d)                                 // turn one screen row round by d bytes (8 px each)
{
  uint8_t *r = display.screen + y * 15;
  uint8_t t[15];
  for (uint8_t i = 0; i < 15; i++) t[(i + 15 + d) % 15] = r[i];
  memcpy(r, t, 15);
}

void termType(TermS &S)                                          // one step of typing
{
  const int16_t y = 9 + S.row * 7;
  if (S.col < 16)
  {
    const int16_t x = termX(S.col);
    fillB(x, y, 3, 5, 0);                                        // the cursor was here
    glyph(x, y, rnd8() & 15);
    S.col++;
    return;
  }
  fillB(98, y, 3, 5, 0);                                         // end of the line: new line
  S.addr += 16;
  if (S.row < 11) S.row++;
  else { TV.shift(7, UP); fillB(0, 86, 120, 10, 0); }
  S.col = 0;
  termHeader(S.addr);
  glyph(1, 9 + S.row * 7, G_PROMPT);
}

void terminal()
{
  TermS &S = *(TermS*)scratch;
  if (scratchFresh())
  {
    S.row = 0; S.col = 0; S.tear = 0; S.bands = 0; S.addr = 0; S.acc = 0;
    TV.clear_screen(); termHeader(0); glyph(1, 9, G_PROMPT);
  }
  FX_PAUSE
  while (S.bands)                                                // put last frame's tear back
  {
    S.bands--;
    const uint8_t *b = S.band + S.bands * 3;
    for (uint8_t y = b[0]; y < b[0] + b[1]; y++) rotRow(y, -(int8_t)b[2]);
  }
  const uint8_t s = cvS();
  if (trigEvent(300)) { while (S.col < 16) termType(S); termType(S); S.tear = 5; }
  S.acc += 13 + s * 13 / 2;                                      // 0.05 .. 0.75 characters a frame
  while (S.acc >= 256)
  {
    S.acc -= 256;
    if (S.col < 16 || rnd8() % 6 == 0) termType(S);
  }
  if ((display.frames & 7) == 0) { fillB(100, 0, 3, 5, 0); glyph(100, 0, rnd8() & 15); }
  fillB(termX(S.col), 9 + S.row * 7, 3, 5, (display.frames & 16) ? 1 : 0);   // the cursor
  showPatternNumber();
  if (S.tear)                                                    // tear 4 bands sideways, for this frame only
  {
    S.tear--;
    for (uint8_t k = 0; k < 4; k++)
    {
      uint8_t *b = S.band + k * 3;
      b[0] = rnd8() % 90; b[1] = 2 + rnd8() % 6; if (b[0] + b[1] > 96) b[1] = 96 - b[0];
      b[2] = (uint8_t)((int8_t)((rnd8() & 1) ? 1 : -1) * (int8_t)(1 + (rnd8() & 1)));
      for (uint8_t y = b[0]; y < b[0] + b[1]; y++) rotRow(y, (int8_t)b[2]);
    }
    S.bands = 4;
  }
  TV.delay_frame(1);
}


//                                                     CIRCUIT BOARD (card 6)
//  A chip in the middle, 12 traces running out with 45-degree bends to little pads, dotted; pulses of light race
//  along them. The chip reads the CV out in hex, 0000..FFFF. CV = pulse speed (and the readout). Trig = a burst:
//  every trace fires (~every 24 s alone). The traces are worked out again each frame from a seed: nothing stored.
//  Scratch: seed, 12 pulse positions (1/4 px along the trace, 0xFFFF = none).
//.........................................................................................................................................

uint8_t boardTrace(uint16_t seed, uint8_t i, uint8_t *tx, uint8_t *ty)   // trace i's 5 corners; returns its length
{
  uint16_t r = seed ^ (uint16_t)(i * 0x9E37);
  #define TRND() (r = r * 25173 + 13849, (uint8_t)(r >> 8))
  const uint8_t side = i & 3;                                    // up, down, left, right
  const int8_t dx = (side == 2) ? -1 : (side == 3) ? 1 : 0, dy = (side == 0) ? -1 : (side == 1) ? 1 : 0;
  const int8_t off = ((int8_t)(TRND() % 5) - 2) * 4;
  int16_t x = 60 + dx * 14 + (dy ? off : 0), y = 48 + dy * 11 + (dx ? off : 0);
  int8_t hx = dx, hy = dy;
  uint8_t len = 0;
  tx[0] = x; ty[0] = y;
  for (uint8_t k = 1; k < 5; k++)
  {
    const uint8_t L = 5 + TRND() % 14;
    x += hx * L; y += hy * L;
    if (x < 3) x = 3; if (x > 116) x = 116; if (y < 3) y = 3; if (y > 92) y = 92;
    tx[k] = x; ty[k] = y;
    const uint8_t dx2 = abs(x - tx[k - 1]), dy2 = abs(y - ty[k - 1]);
    len += dx2 > dy2 ? dx2 : dy2;
    if (TRND() & 1) { if (hx && !hy) hy = (TRND() & 1) ? 1 : -1; else if (hy && !hx) hx = (TRND() & 1) ? 1 : -1; }
    else { if (hx && hy) { if (TRND() & 1) hx = 0; else hy = 0; } }
  }
  #undef TRND
  return len;
}

void tracePoint(const uint8_t *tx, const uint8_t *ty, int16_t d, int16_t *x, int16_t *y)   // the point d px along
{
  if (d < 0) d = 0;
  for (uint8_t k = 1; k < 5; k++)
  {
    const int16_t ddx = tx[k] - tx[k - 1], ddy = ty[k] - ty[k - 1];
    const int16_t sl = max(abs(ddx), abs(ddy));
    if (d <= sl && sl) { *x = tx[k - 1] + ddx * d / sl; *y = ty[k - 1] + ddy * d / sl; return; }
    d -= sl;
  }
  *x = tx[4]; *y = ty[4];
}

void circuitBoard()
{
  CircuitS &S = *(CircuitS*)scratch;
  if (scratchFresh()) { S.seed = ((uint16_t)rnd8() << 8) | rnd8(); for (uint8_t i = 0; i < 12; i++) S.p[i] = 0xFFFF; }
  FX_PAUSE
  const uint8_t s = cvS();
  int16_t a = avgValue - 416; if (a < 0) a = 0; if (a > 448) a = 448;   // 26..54 -> 0..448
  const uint16_t hexv = (uint32_t)a * 65535 / 448;
  const boolean burst = trigEvent(1440);

  TV.delay_frame(1);
  TV.clear_screen();
  uint8_t tx[5], ty[5];
  for (uint8_t i = 0; i < 12; i++)
  {
    const uint8_t len = boardTrace(S.seed, i, tx, ty);
    for (uint8_t k = 1; k < 5; k++) lnDot(tx[k - 1], ty[k - 1], tx[k], ty[k], 1);
    px(tx[4] - 1, ty[4], 1); px(tx[4] + 1, ty[4], 1); px(tx[4], ty[4] - 1, 1); px(tx[4], ty[4] + 1, 1);   // the pad
    if (burst || (S.p[i] == 0xFFFF && rnd8() < 2)) S.p[i] = 0;
    if (S.p[i] != 0xFFFF)
    {
      S.p[i] += 1 + s * 6 / 28;
      const int16_t d = S.p[i] >> 2;
      int16_t ax, ay, bx, by;
      tracePoint(tx, ty, d - 7, &ax, &ay);
      tracePoint(tx, ty, d > len ? len : d, &bx, &by);
      ln(ax, ay, bx, by, 1);
      if (d > len + 7) S.p[i] = 0xFFFF;
    }
  }
  fillB(46, 37, 29, 23, 0); boxB(46, 37, 29, 23, 1); boxB(48, 39, 25, 19, 1);   // the chip
  for (uint8_t k = 0; k < 6; k++) { const uint8_t x = 49 + k * 4; px(x, 35, 1); px(x, 36, 1); px(x, 60, 1); px(x, 61, 1); }
  hexOut(52, 46, hexv, 4);
  showPatternNumber();
}


//                                                     RADAR SCOPE (card 7)
//  Range rings, cross hairs, a sweeping beam with an afterglow; contacts light up as the beam passes, then fade.
//  CV = sweep speed. Trig = 3 new contacts (up to 14; ~every 20 s alone). Top left: how many contacts.
//  Scratch: beam angle, count, each contact's angle (256 a turn), range and glow timer.
//.........................................................................................................................................

// SPIKE 2026-12-21 (rack: "blinks a lot"): no clearing; the beam, contacts and count are taken off where they
// were and drawn where they are now, the rings and cross hairs redrawn in between.
void radarStill()
{
  ellArc(60, 48, 15, 15, 0, 16384, 36, 4, 1);
  ellArc(60, 48, 30, 30, 0, 16384, 72, 4, 1);
  TV.draw_circle(60, 48, 45, 1);                                 // 15..105 x 3..93: on screen
  lnDot(15, 48, 105, 48, 1); lnDot(60, 3, 60, 93, 1);
}

void radarMoving(RadarS &S, uint8_t c)
{
  for (uint8_t k = 0; k < 6; k++)                                // the beam and its afterglow
  {
    const uint16_t a = S.a - k * 131;
    const int16_t x = 60 + cosP(a) * 45 / 127, y = 48 + sinP(a) * 45 / 127;
    if (k && c) lnDot(60, 48, x, y, 1); else ln(60, 48, x, y, c);
  }
  for (uint8_t i = 0; i < S.n; i++)
  {
    const uint16_t ca = (uint16_t)S.ca[i] << 6;
    const int16_t x = 60 + cosP(ca) * S.cr[i] / 127, y = 48 + sinP(ca) * S.cr[i] / 127;
    if (!c) fillB(x - 1, y - 1, 3, 3, 0);
    else if (S.ct[i] > 40) fillB(x - 1, y - 1, 3, 3, 1); else if (S.ct[i] && (S.ct[i] & 4)) px(x, y, 1);
  }
  if (c) glyph(2, 2, S.n); else fillB(2, 2, 3, 5, 0);
}

void radarScope()
{
  RadarS &S = *(RadarS*)scratch;
  if (scratchFresh())
  {
    S.a = 0; S.n = 6;
    for (uint8_t i = 0; i < 6; i++) { S.ca[i] = rnd8(); S.cr[i] = 8 + rnd8() % 34; S.ct[i] = 0; }
    TV.delay_frame(1); TV.clear_screen(); radarStill(); radarMoving(S, 1);
  }
  FX_PAUSE
  const boolean more = trigEvent(1200);
  const uint8_t s = cvS();
  TV.delay_frame(1);
  radarMoving(S, 0);
  if (more)
    for (uint8_t k = 0; k < 3; k++)
    {
      if (S.n == 14) { memmove(S.ca, S.ca + 1, 13); memmove(S.cr, S.cr + 1, 13); memmove(S.ct, S.ct + 1, 13); S.n--; }
      S.ca[S.n] = rnd8(); S.cr[S.n] = 8 + rnd8() % 34; S.ct[S.n] = 0; S.n++;
    }
  const uint16_t da = 26 + s * 11 / 2;
  S.a = (S.a + da) & 16383;
  for (uint8_t i = 0; i < S.n; i++)
  {
    if ((uint16_t)((S.a - ((uint16_t)S.ca[i] << 6)) & 16383) < da) S.ct[i] = 120;
    else if (S.ct[i]) S.ct[i]--;
  }
  radarMoving(S, 1);
  radarStill();
  showPatternNumber();
}


//                                                     ORBIT GLOBE (card 8)
//  A turning wireframe globe (3 latitudes, front solid and back dashed; 3 meridians) with two satellites.
//  CV = how fast the globe spins. Trig = uplink: a beam from the ground to a satellite, blinking (~every 20 s alone).
//.........................................................................................................................................

// SPIKE 2026-12-21 (rack: "blinks a lot", "satellites way too slow"): no clearing (the meridians, satellites and
// uplink are taken off and put back), and the satellites go about 3x faster (an orbit in ~3.5 s).
void globeStill()
{
  const int16_t cx = 60, cy = 50, R = 28;
  TV.draw_circle(cx, cy, R, 1);                                  // 32..88 x 22..78
  for (int8_t l = -1; l <= 1; l++)                               // latitudes: -0.6, 0, 0.6 radians
  {
    const uint16_t lat = (uint16_t)(l * 1565);
    const int16_t y = cy + sinP(lat) * R / 127, rx = cosP(lat) * R / 127, ry = rx * 28 / 127;
    ellArc(cx, y, rx, ry, 0, 8192, 20, 0, 1);
    ellArc(cx, y, rx, ry, 8192, 8192, 20, 4, 1);
  }
}

void globeMeridians(GlobeS &S, uint8_t c)                       // drawn with the widths in S.mr
{
  for (uint8_t k = 0; k < 3; k++) ellArc(60, 50, S.mr[k], 28, 0, 16384, 32, 0, c);
}

void globeMoving(GlobeS &S, uint8_t c)
{
  const int16_t cx = 60, cy = 50;
  int16_t sx[2], sy[2];
  for (uint8_t i = 0; i < 2; i++)                                // satellites
  {
    const uint16_t a = i ? S.t2 : S.t;
    sx[i] = cx + cosP(a) * (i ? 46 : 52) / 127; sy[i] = cy + sinP(a) * (i ? 22 : 12) / 127;
    if (!c) { fillB(sx[i] - 4, sy[i] - 1, 9, 3, 0); continue; }
    fillB(sx[i] - 1, sy[i] - 1, 3, 3, 1);
    ln(sx[i] - 4, sy[i], sx[i] - 2, sy[i], 1); ln(sx[i] + 2, sy[i], sx[i] + 4, sy[i], 1);
  }
  if (S.upOn)
  {
    const int16_t gx = cx + cosP(S.lon + S.r) * 17 / 127, gy = cy - 8;
    ln(gx, gy, sx[S.sat], sy[S.sat], c);
    TV.draw_circle(gx, gy, 2, c);
  }
}

void orbitGlobe()
{
  GlobeS &S = *(GlobeS*)scratch;
  if (scratchFresh())
  {
    S.r = 0; S.t = 0; S.t2 = 5215; S.up = 0; S.sat = 0; S.lon = 0; S.upOn = 0;
    for (uint8_t k = 0; k < 3; k++) S.mr[k] = abs(cosP(k * 5461)) * 28 / 127;
    TV.delay_frame(1); TV.clear_screen(); globeStill(); globeMeridians(S, 1); globeMoving(S, 1);
  }
  FX_PAUSE
  const boolean link = trigEvent(1200);
  const uint8_t s = cvS();
  TV.delay_frame(1);
  globeMoving(S, 0);
  if (link) { S.up = 80; S.sat = rnd8() & 1; S.lon = (uint16_t)rnd8() << 6; }
  S.r += 7 + s * 2; S.t += 160; S.t2 -= 112;                    // SPIKE: faster again (an orbit in ~1.7 s)
  uint8_t mr[3];
  for (uint8_t k = 0; k < 3; k++) mr[k] = abs(cosP(S.r + k * 5461)) * 28 / 127;
  if (mr[0] != S.mr[0] || mr[1] != S.mr[1] || mr[2] != S.mr[2]) { globeMeridians(S, 0); memcpy(S.mr, mr, 3); }   // off only if they've turned
  if (S.up) S.up--;
  S.upOn = S.up && (S.up & 8);
  globeMoving(S, 1);
  globeMeridians(S, 1);
  globeStill();
  showPatternNumber();
}


//                                                     TUNNEL (card F)
//  Frames rush out from a centre that drifts slowly round, so the tunnel bends.
//  CV = speed through the tunnel. Trig = the frames change shape: squares, diamonds, octagons (~every 25 s alone).
//.........................................................................................................................................

void tunnel()
{
  TunnelS &S = *(TunnelS*)scratch;
  if (scratchFresh()) { S.u = 0; S.t = 0; S.t2 = 0; S.k = 0; }
  FX_PAUSE
  if (trigEvent(1500)) S.k = (S.k + 1) % 3;
  const uint8_t s = cvS();
  S.u = (S.u + 9 + s * 2) % 2304;
  S.t += 13; S.t2 += 10;

  TV.delay_frame(1);
  TV.clear_screen();
  const uint8_t N = (S.k == 2) ? 8 : 4;
  const uint16_t rot = (S.k == 0) ? 2048 : (S.k == 1) ? 0 : 1024;
  const uint16_t step = 16384 / N;
  for (uint8_t i = 0; i < 9; i++)
  {
    const uint16_t f = (uint32_t)((i * 256 + S.u) % 2304) * 256 / 2304;   // 0 far .. 255 near
    const int16_t sz = 3 + (uint32_t)f * f * 95 / 65536;
    const int16_t cx = 60 + (int32_t)sinP(S.t) * 14 * (256 - f) / (127L * 256);
    const int16_t cy = 48 + (int32_t)cosP(S.t2) * 10 * (256 - f) / (127L * 256);
    int16_t ox = 0, oy = 0;
    for (uint8_t k = 0; k <= N; k++)
    {
      const uint16_t a = rot + step * k;
      const int16_t x = cx + (int32_t)cosP(a) * sz * 5 / 508, y = cy + (int32_t)sinP(a) * sz / 127;
      if (k) ln(ox, oy, x, y, 1);
      ox = x; oy = y;
    }
  }
  showPatternNumber();
}


//                                                     ICE BREAKER (card 9)
//  A data core behind 4 walls of ICE, each a dashed square marching round (every other one the other way). A probe
//  drills in from the edge; the wall crumbles pixel by pixel, then shatters into flying debris. When the core falls
//  the screen flashes and the ICE rebuilds. (SPIKE: the corner meter removed.)
//  CV = how hard the probe drills (17 s to 2 s a wall). Trig = breach: the wall shatters at once (~every 25 s alone).
//  Scratch: wall, flash, probe position, march, debris timer, wall strength, 32 debris (x, y px; vx, vy 1/16 px).
//.........................................................................................................................................
const uint8_t iceHW[4] PROGMEM = {46, 35, 24, 13};
const uint8_t iceHH[4] PROGMEM = {40, 31, 22, 12};

void iceProbe(IceS &S)
{
  const uint8_t side = rnd8() & 3, u = rnd8();
  if (side < 2) { S.ax = 2 + (u * 116 >> 8); S.ay = side ? 94 : 1; }
  else          { S.ay = 2 + (u * 92 >> 8);  S.ax = (side == 3) ? 118 : 1; }
}

void iceBreak(IceS &S)
{
  const int16_t hw = pgm_read_byte(&iceHW[S.k]), hh = pgm_read_byte(&iceHH[S.k]);
  for (uint8_t i = 0; i < 32; i++)
  {
    const uint8_t sd = rnd8() & 3;
    const int16_t t = (int16_t)rnd8() - 128;
    const int16_t x = 60 + (sd < 2 ? t * hw / 128 : (sd == 2 ? -hw : hw));
    const int16_t y = 48 + (sd >= 2 ? t * hh / 128 : (sd == 0 ? -hh : hh));
    S.d[i][0] = x; S.d[i][1] = y;
    S.d[i][2] = (uint8_t)(int8_t)((x - 60) * 8 / 25 + (int8_t)(rnd8() % 9) - 4);
    S.d[i][3] = (uint8_t)(int8_t)((y - 48) * 8 / 25 + (int8_t)(rnd8() % 9) - 4);
  }
  S.dt = 60; S.k++; S.hp = 65535; iceProbe(S);
  if (S.k >= 4) S.flash = 32;
}

void iceBreaker()
{
  IceS &S = *(IceS*)scratch;
  if (scratchFresh()) { S.k = 0; S.flash = 0; S.dt = 0; S.hp = 65535; S.off = 0; iceProbe(S); }
  FX_PAUSE
  if (S.flash)                                                   // the core has fallen
  {
    S.flash--;
    TV.delay_frame(1);
    TV.fill((S.flash & 4) ? WHITE : BLACK);
    if (!S.flash) { S.k = 0; S.hp = 65535; S.dt = 0; iceProbe(S); }
    showPatternNumber();
    return;
  }
  const uint8_t s = cvS();
  if (trigEvent(1500)) iceBreak(S);
  else { const uint16_t drain = 65 + s * 16; if (S.hp <= drain) iceBreak(S); else S.hp -= drain; }
  if (S.flash) return;
  S.off++;

  TV.delay_frame(1);
  TV.clear_screen();
  for (uint8_t w = S.k; w < 4; w++)                              // the walls
  {
    const int16_t hw = pgm_read_byte(&iceHW[w]), hh = pgm_read_byte(&iceHH[w]);
    const int16_t a = 2 * hw, b = 2 * hh, per = 2 * (a + b);
    int16_t off = (int16_t)(((uint32_t)S.off * (10 + 3 * w) / 80) % 6);
    if (w & 1) off = 6 - off;
    const uint8_t keep = S.hp >> 8;
    for (int16_t i = 0; i < per; i++)
    {
      if ((i + off) % 6 >= 4) continue;
      if (w == S.k && (uint8_t)((uint16_t)((i + w * 977u) * 40503u) >> 8) > keep) continue;
      int16_t x, y;
      if (i < a)              { x = 60 - hw + i;               y = 48 - hh; }
      else if (i < a + b)     { x = 60 + hw;                   y = 48 - hh + (i - a); }
      else if (i < 2 * a + b) { x = 60 + hw - (i - a - b);     y = 48 + hh; }
      else                    { x = 60 - hw;                   y = 48 + hh - (i - 2 * a - b); }
      px(x, y, 1);
    }
  }
  fillB(55, 44, 11, 9, 1); fillB(57, 46, 7, 5, 0); glyph(59, 46, G_HASH);   // the core
  if (S.k < 4)                                                   // the probe
  {
    const int16_t hw = pgm_read_byte(&iceHW[S.k]), hh = pgm_read_byte(&iceHH[S.k]);
    const int16_t dx = 60 - S.ax, dy = 48 - S.ay;
    const uint16_t mx = dx ? (uint16_t)(hw * 256 / abs(dx)) : 65535, my = dy ? (uint16_t)(hh * 256 / abs(dy)) : 65535;
    const int16_t m = mx < my ? mx : my;
    const int16_t hx = 60 - (int32_t)dx * m / 256, hy = 48 - (int32_t)dy * m / 256;
    lnDot(S.ax, S.ay, hx, hy, 1);
    if (display.frames & 2) { ln(hx - 2, hy, hx + 2, hy, 1); ln(hx, hy - 2, hx, hy + 2, 1); }
    else TV.draw_circle(hx, hy, 2, 1);
    fillB(S.ax - 1, S.ay - 1, 3, 3, 1);
  }
  if (S.dt)                                                      // the debris
  {
    S.dt--;
    for (uint8_t i = 0; i < 32; i++)
    {
      uint8_t *d = S.d[i];
      if (d[0] == 255) continue;
      const int16_t x = d[0] + (((int8_t)d[2] + (int16_t)(rnd8() & 15)) >> 4);
      const int16_t y = d[1] + (((int8_t)d[3] + (int16_t)(rnd8() & 15)) >> 4);
      if (x < 1 || x > 118 || y < 1 || y > 94) { d[0] = 255; continue; }
      d[0] = x; d[1] = y;
      px(x, y, 1);
    }
  }
  showPatternNumber();
}


//                                                     SIGNAL INTERCEPT (card 12)
//  A radio-spy waterfall: the live spectrum along the top and its history falling down the screen as speckles.
//  Stations come and go; one carrier follows the CV across the dial. Trig = a burst of data sweeps across the band
//  (~every 10 s alone). The waterfall IS the screen: each step moves rows 21..94 down one (memmove) and writes row 21.
//  Runs every other frame (30 steps a second, like the mock-up). Scratch: up to 4 stations, burst, toggles.
//.........................................................................................................................................
const uint8_t gauss6[9] PROGMEM = {255, 216, 131, 57, 18, 4, 1, 0, 0};   // exp(-d^2/6)
const uint8_t gauss3[7] PROGMEM = {255, 183, 67, 13, 1, 0, 0};          // exp(-d^2/3)

void signalIntercept()
{
  SignalS &S = *(SignalS*)scratch;
  if (scratchFresh())
  {
    S.n = 2; S.f[0] = 20; S.a[0] = 255; S.life[0] = 400; S.f[1] = 90; S.a[1] = 178; S.life[1] = 300;
    S.odd = 0; S.trig = 0; S.burst = -1;
    TV.clear_screen();
  }
  FX_PAUSE
  if (trigEvent(600)) S.trig = 1;                                // read every frame, used every other one
  if ((S.odd ^= 1)) { TV.delay_frame(1); return; }
  if (S.trig) { S.trig = 0; S.burst = 0; }
  if (rnd8() % 120 == 0 && S.n < 4) { S.f[S.n] = 6 + rnd8() % 108; S.a[S.n] = 128 + (rnd8() >> 1); S.life[S.n] = 200 + rnd8() + (rnd8() >> 1) + (rnd8() >> 2); S.n++; }
  for (uint8_t j = 0; j < S.n; )
  {
    if (--S.life[j]) { j++; continue; }
    S.n--; S.f[j] = S.f[S.n]; S.a[j] = S.a[S.n]; S.life[j] = S.life[S.n];   // gone: last one takes its place
  }
  const uint8_t s = cvS();
  const uint8_t cvx = 6 + s * 108 / 28;

  TV.delay_frame(1);
  memmove(display.screen + 22 * 15, display.screen + 21 * 15, 74 * 15);   // the waterfall falls one row
  fillB(0, 0, 120, 20, 0);
  uint8_t *row = display.screen + 21 * 15;
  uint8_t bits = 0;
  int16_t py = 18;
  for (uint8_t x = 0; x < 120; x++)
  {
    uint16_t v = rnd8() >> 2;                                    // noise
    for (uint8_t j = 0; j < S.n; j++) { const uint8_t d = abs((int16_t)x - S.f[j]); if (d < 9) v += (uint16_t)S.a[j] * pgm_read_byte(&gauss6[d]) / 255; }
    { const uint8_t d = abs((int16_t)x - cvx); if (d < 7) v += (uint16_t)280 * pgm_read_byte(&gauss3[d]) / 255; }
    if (S.burst >= 0) { const int16_t c = S.burst * 4; if (x > c - 18 && x < c) v += (rnd8() * 4) / 5; }
    bits = (bits << 1) | (v > 38 + ((rnd8() * 204) >> 8) ? 1 : 0);
    if ((x & 7) == 7) row[x >> 3] = bits;
    const int16_t y = 18 - (v * 12 / 256 > 16 ? 16 : v * 12 / 256);
    if (x) TV.draw_line(x - 1, py, x, y, 1);
    py = y;
  }
  TV.draw_row(19, 0, 119, 1);
  px(cvx, 0, 1); TV.draw_row(1, cvx - 1, cvx + 1, 1);
  if (S.burst >= 0 && ++S.burst > 34) S.burst = -1;
  showPatternNumber();
}


//                                                     NETWORK (card 5)
//  A network map: 11 nodes (a star, three clusters or a mesh) joined by links, packets hopping along them, nodes taken over
//  one by one (a ring pulses out). Owned links go solid. When all are owned: a new network.
//  CV = packet speed. Trig = own a node (~every 10 s alone). Top left: nodes owned (hex) and B.
//  Scratch: nodes x / y / ring, owned bits, links, 5 packets (link, how far).
//.........................................................................................................................................

const uint8_t netClusterXY[22] PROGMEM = { 30,30, 90,30, 60,74,  12,18, 14,44, 36,10,  108,18, 106,44, 84,10,  42,86, 78,86 };
const uint8_t netClusterLinks[24] PROGMEM = { 0,1, 1,2, 2,0,  0,3, 0,4, 0,5,  1,6, 1,7, 1,8,  2,9, 2,10,  4,9 };

void netBuild(NetS &S)
{
  const uint8_t kind = rnd8() % 3;
  for (uint8_t i = 0; i < 11; i++)
  {
    const uint16_t a = (uint32_t)i * 16384 / 11 + rnd8() * 3;
    const int16_t r = (kind == 1) ? 38 : 12 + rnd8() % 30;
    S.nx[i] = 60 + (int32_t)cosP(a) * r * 13 / 1270; S.ny[i] = 48 + (int32_t)sinP(a) * r * 95 / 12700; S.ring[i] = 0;
  }
  S.own = 0; S.nl = 0;
  #define NETLINK(p, q) { S.la[S.nl] = (p); S.lb[S.nl] = (q); S.nl++; }
  if (kind == 0) { S.nx[0] = 60; S.ny[0] = 48; for (uint8_t i = 1; i < 11; i++) NETLINK(0, i); for (uint8_t i = 1; i < 11; i += 3) NETLINK(i, i + 1 < 11 ? i + 1 : 1); }
  else if (kind == 1)                                            // SPIKE: three clusters (picked from the options page)
  {                                                              // hubs 0-2 in a triangle, each with its own group;
    const boolean flip = rnd8() & 1;                             // jittered, upside down half the time
    for (uint8_t i = 0; i < 11; i++)
    {
      const int8_t jx = (int8_t)(rnd8() % 7) - 3, jy = (int8_t)(rnd8() % 7) - 3;
      int16_t x = pgm_read_byte(&netClusterXY[i * 2]) + jx, y = pgm_read_byte(&netClusterXY[i * 2 + 1]) + jy;
      x = constrain(x, 8, 112); y = constrain(y, 10, 86);
      S.nx[i] = x; S.ny[i] = flip ? 96 - y : y;
    }
    for (uint8_t l = 0; l < 12; l++) NETLINK(pgm_read_byte(&netClusterLinks[l * 2]), pgm_read_byte(&netClusterLinks[l * 2 + 1]));
  }
  else for (uint8_t i = 0; i < 11; i++) { NETLINK(i, (i + 1) % 11); NETLINK(i, (i + 3 + rnd8() % 4) % 11); }
  #undef NETLINK
  for (uint8_t k = 0; k < 5; k++) { S.pl[k] = rnd8() % S.nl; S.pf[k] = rnd8(); }
}

void network()
{
  NetS &S = *(NetS*)scratch;
  if (scratchFresh()) netBuild(S);
  FX_PAUSE
  if (trigEvent(600))
  {
    uint8_t freeN = 0;
    for (uint8_t i = 0; i < 11; i++) if (!(S.own & (1 << i))) freeN++;
    if (!freeN) netBuild(S);
    else
    {
      uint8_t pick = rnd8() % freeN;
      for (uint8_t i = 0; i < 11; i++) if (!(S.own & (1 << i)) && !pick--) { S.own |= 1 << i; S.ring[i] = 1; break; }
    }
  }
  const uint8_t s = cvS();
  for (uint8_t k = 0; k < 5; k++) { const uint8_t f = S.pf[k] + 1 + s * 8 / 28; if (f < S.pf[k]) S.pl[k] = rnd8() % S.nl; S.pf[k] = f; }

  TV.delay_frame(1);
  TV.clear_screen();
  for (uint8_t l = 0; l < S.nl; l++)
  {
    const uint8_t p = S.la[l], q = S.lb[l];
    if ((S.own & (1 << p)) && (S.own & (1 << q))) ln(S.nx[p], S.ny[p], S.nx[q], S.ny[q], 1);
    else lnDot(S.nx[p], S.ny[p], S.nx[q], S.ny[q], 1);
  }
  for (uint8_t i = 0; i < 11; i++)
  {
    const uint8_t x = S.nx[i], y = S.ny[i];
    fillB(x - 2, y - 2, 5, 5, 0);
    TV.draw_circle(x, y, 2, 1);                                  // nodes sit at 7..113 x 9..87: on screen
    if (S.own & (1 << i)) fillB(x - 1, y - 1, 3, 3, 1);
    if (S.ring[i]) { ellArc(x, y, 3 + (S.ring[i] >> 2), 3 + (S.ring[i] >> 2), 0, 16384, 20, 0, 1); if (++S.ring[i] > 40) S.ring[i] = 0; }
  }
  for (uint8_t k = 0; k < 5; k++)
  {
    const uint8_t p = S.la[S.pl[k]], q = S.lb[S.pl[k]];
    const int16_t x = S.nx[p] + ((int16_t)(S.nx[q] - S.nx[p]) * S.pf[k]) / 256, y = S.ny[p] + ((int16_t)(S.ny[q] - S.ny[p]) * S.pf[k]) / 256;
    fillB(x, y, 2, 2, 1);
  }
  uint8_t owned = 0;
  for (uint8_t i = 0; i < 11; i++) if (S.own & (1 << i)) owned++;
  glyph(2, 2, owned); glyph(10, 2, 11);
  showPatternNumber();
}


//                                                     ORIGIN 源 (card 13, after SPIKE's picture)
//  The kanji 源 (minamoto: source, origin) as a neon outline in a ring broken at four points, over dashed stripes
//  that slide (odd rows one way, even rows the other) and stop short of the character.
//  CV = how fast the stripes slide. Trig = the stripes turn round (~every 20 s alone). The outline draws itself in,
//  swept round like a clock hand, when the pattern starts and every ~20 s. Bitmaps (outline + the shape grown by 2 px) in kanji_bitmaps.h, from Noto Sans JP.
//  The stripes' dashes are worked out from the row number each frame: nothing stored. Scratch: slide, draw-in.
//.........................................................................................................................................
#define ORIGIN_X 27                                              // the 66x66 bitmap sits at 27..92 x 15..80
#define ORIGIN_Y 15
const uint8_t stripeHalf[21] PROGMEM = {0, 15, 22, 27, 30, 33, 35, 37, 38, 38, 39, 38, 38, 37, 35, 33, 30, 27, 22, 15, 0};

inline boolean bitAt(const uint8_t *bm, uint8_t wb, uint8_t x, uint8_t y) { return (pgm_read_byte(bm + y * wb + (x >> 3)) >> (7 - (x & 7))) & 1; }

uint16_t angleOf(int16_t u, int16_t v)                           // angle of (u right, v up) from straight up, clockwise: 0..16383
{
  const uint16_t au = abs(u), av = abs(v);
  uint16_t a;
  if (!au && !av) return 0;
  if (au <= av) { const uint16_t t = (au << 8) / av; a = (2048UL * t + 712UL * t * (256 - t) / 256) >> 8; }
  else          { const uint16_t t = (av << 8) / au; a = 4096 - ((2048UL * t + 712UL * t * (256 - t) / 256) >> 8); }
  if (v < 0) a = 8192 - a;
  if (u < 0) a = (16384 - a) & 16383;
  return a;
}

// SPIKE 2026-12-21 (rack: "blinks too much"; trig "never seems to have time to draw the kanji"):
//  - no more clearing: each stripe row is wiped and redrawn on its own (with the outline's pixels on that row),
//    so the ring and the rest of the outline never go dark.
//  - trig now turns the stripes round (both sets reverse); by itself every ~10 s.
//  - the outline draws itself in when the pattern starts and again by itself every ~20 s, and nothing cuts it short.
void originOutline(uint16_t lim, int8_t onlyRow, uint8_t c)      // the outline (up to angle lim); onlyRow >= 0: just that row
{
  const uint8_t y0 = onlyRow < 0 ? 0 : onlyRow, y1 = onlyRow < 0 ? 66 : onlyRow + 1;
  for (uint8_t gy = y0; gy < y1; gy++)
    for (uint8_t b = 0; b < 9; b++)
    {
      const uint8_t v = pgm_read_byte(kanjiOriginOutline + gy * 9 + b);
      if (!v) continue;
      for (uint8_t k = 0; k < 8; k++) if (v & (0x80 >> k))
      {
        const uint8_t gx = b * 8 + k;
        if (lim < 16384 && angleOf(gx - 33, 33 - gy) > lim) continue;
        TV.set_pixel(ORIGIN_X + gx, ORIGIN_Y + gy, c);
      }
    }
}

void originStripes(uint8_t r, uint8_t sh, uint16_t lim)        // stripe row r: wipe it, draw its dashes, put the outline back
{
  const uint8_t y = 8 + r * 4, hw = pgm_read_byte(&stripeHalf[r]);
  const int16_t lo = 60 - hw, hi = 60 + hw;
  TV.draw_row(y, lo, hi, 0);
  const int16_t shift = (r & 1) ? sh : 200 - sh;
  uint16_t rr = r * 7919 + 1;
  uint8_t x0 = 0;
  while (x0 < 200)
  {
    rr = rr * 25173 + 13849; const uint8_t L = 6 + (rr >> 8) % 26;
    rr = rr * 25173 + 13849; const uint8_t gap = 3 + (rr >> 8) % 6;
    int16_t x = (int16_t)((x0 + shift) % 200) - 40;
    for (uint8_t i = 0; i < L && x0 + i < 200; i++, x++)
    {
      if (x >= 160) x -= 200;
      if (x < lo || x > hi) continue;
      const int16_t gx = x - ORIGIN_X, gy = y - ORIGIN_Y;
      if (gx >= 0 && gx < 66 && gy >= 0 && gy < 66 && bitAt(kanjiOriginGrown, 9, gx, gy)) continue;
      TV.set_pixel(x, y, 1);
    }
    x0 += L + gap;
  }
  const int8_t gy = y - ORIGIN_Y;
  if (gy >= 0 && gy < 66) originOutline(lim, gy, 1);
}

void origin()
{
  OriginS &S = *(OriginS*)scratch;
  if (scratchFresh())
  {
    S.pos = 0; S.dir = 1; S.draw = 0; S.autoT = 0; S.handOn = 0; S.lastSh = 255;
    TV.delay_frame(1); TV.clear_screen();
    for (uint8_t q = 0; q < 4; q++) ellArc(60, 48, 45, 45, q * 4096 + 137, 3822, 24, 0, 1);   // the ring, gaps at 12, 3, 6, 9
  }
  FX_PAUSE
  if (trigEvent(1200)) S.dir = -S.dir;
  boolean restart = false;
  if (++S.autoT >= 1200) { S.autoT = 0; if (S.draw >= 1024) { S.draw = 0; restart = true; } }
  const uint8_t s = cvS();
  const uint8_t speed = 2 + s * 12 / 28;
  S.pos = (S.pos + 3200 + (S.dir > 0 ? speed : -(int16_t)speed)) % 3200;

  TV.delay_frame(1);
  if (restart) originOutline(16384, -1, 0);                      // the old outline off: it draws itself in again
  if (S.handOn) ln(60, 48, S.hx, S.hy, 0);                       // the clock hand off
  if (S.draw < 1024) S.draw = (S.draw + 13 > 1024) ? 1024 : S.draw + 13;
  const uint16_t lim = (S.draw >= 1024) ? 16384 : S.draw * 16;
  const uint8_t sh = S.pos >> 4;
  if (sh != S.lastSh || restart) { for (uint8_t r = 1; r < 20; r++) originStripes(r, sh, lim); S.lastSh = sh; }   // only when they've moved
  if (S.draw < 1024 || S.handOn) originOutline(lim, -1, 1);      // while drawing in (and once after): all of it
  if (S.draw < 1024) { S.hx = 60 + sinP(lim) * 40 / 127; S.hy = 48 - cosP(lim) * 40 / 127; ln(60, 48, S.hx, S.hy, 1); S.handOn = 1; }
  else S.handOn = 0;
  showPatternNumber();
}


//                                                     KODOKUSHI 孤独死 (card 14)
//  The lonely death: 孤 独 死 one at a time, big and solid, crumbling pixel by pixel into dust that falls and settles
//  in a heap at the bottom. The word stands small down the right side, the current character boxed.
//  CV = how fast it crumbles (it speeds up as it goes). Trig = the next character at once; it moves on by itself
//  when almost all of it has gone. The character and the heap live on the screen; dust is drawn with XOR so it can
//  fall past the character without harming it. Bitmaps from Noto Serif JP (big) and Noto Sans JP (small).
//  Scratch: which character, pixels left, speed, 32 dust grains (x, y in 1/16 px, speed).
//.........................................................................................................................................
#define KODOKU_X 8                                               // the 64x64 character sits at 8..71 x 6..69
#define KODOKU_Y 6
const uint8_t * const kodokuBig[3] PROGMEM = { kanji_kodoku0, kanji_kodoku1, kanji_kodoku2 };
const uint8_t * const kodokuSmall[3] PROGMEM = { kanji_small0, kanji_small1, kanji_small2 };

void blitBits(uint8_t x0, uint8_t y0, const uint8_t *bm, uint8_t w, uint8_t h)   // a bitmap's set pixels (all on screen)
{
  const uint8_t wb = (w + 7) >> 3;
  for (uint8_t y = 0; y < h; y++)
    for (uint8_t x = 0; x < w; x++) if (bitAt(bm, wb, x, y)) TV.set_pixel(x0 + x, y0 + y, 1);
}

void kodokuNext(KodokuS &S)
{
  S.i = (S.i + 1) % 3;
  TV.clear_screen();
  const uint8_t *big = (const uint8_t*)pgm_read_word(&kodokuBig[S.i]);
  blitBits(KODOKU_X, KODOKU_Y, big, 64, 64);
  uint16_t n = 0;
  for (uint16_t k = 0; k < 512; k++) { uint8_t v = pgm_read_byte(big + k); while (v) { n += v & 1; v >>= 1; } }
  S.live = n; S.n0 = n; S.acc = 0;
  for (uint8_t d = 0; d < 32; d++) S.dy[d] = 0xFFFF;
  for (uint8_t k = 0; k < 3; k++) blitBits(97, 12 + k * 26, (const uint8_t*)pgm_read_word(&kodokuSmall[k]), 20, 20);
  boxB(95, 10 + S.i * 26, 24, 24, 1);
}

void kodokushi()
{
  KodokuS &S = *(KodokuS*)scratch;
  if (scratchFresh()) { S.i = 2; kodokuNext(S); }
  FX_PAUSE
  const uint8_t s = cvS();
  TV.delay_frame(1);
  for (uint8_t d = 0; d < 32; d++) if (S.dy[d] != 0xFFFF) TV.set_pixel(S.dx[d], S.dy[d] >> 4, 2);   // dust off (XOR)
  boolean dustLeft = false;
  for (uint8_t d = 0; d < 32; d++) if (S.dy[d] != 0xFFFF) dustLeft = true;
  if (trigEvent(60000) || (S.live < S.n0 / 16 && !dustLeft)) { kodokuNext(S); showPatternNumber(); return; }

  S.acc += ((uint32_t)(64 + s * 36) * (256 + 768UL * (S.n0 - S.live) / S.n0)) >> 8;
  while (S.acc >= 256)                                           // crumble
  {
    S.acc -= 256;
    for (uint8_t tries = 0; tries < 12; tries++)
    {
      const uint8_t x = KODOKU_X + (rnd8() & 63), y = KODOKU_Y + (rnd8() & 63);
      if (!TV.get_pixel(x, y)) continue;
      TV.set_pixel(x, y, 0);
      if (S.live) S.live--;
      for (uint8_t d = 0; d < 32; d++) if (S.dy[d] == 0xFFFF) { S.dx[d] = x; S.dy[d] = (uint16_t)y << 4; S.dv[d] = 2 + rnd8() % 6; break; }
      break;
    }
  }
  for (uint8_t d = 0; d < 32; d++) if (S.dy[d] != 0xFFFF)        // dust falls, drifts, settles
  {
    S.dy[d] += S.dv[d];
    if (rnd8() < 20) { const uint8_t x = S.dx[d] + ((rnd8() & 1) ? 1 : -1); if (x <= 95) S.dx[d] = x; }
    const uint8_t x = S.dx[d], y = S.dy[d] >> 4;
    if (y >= 94 || (y > 70 && TV.get_pixel(x, y + 1)))
    {
      if (y >= 82) TV.set_pixel(x, y > 94 ? 94 : y, 1);          // onto the heap (at most 12 high)
      S.dy[d] = 0xFFFF;
      continue;
    }
    TV.set_pixel(x, y, 2);                                       // dust on (XOR)
  }
  showPatternNumber();
}
