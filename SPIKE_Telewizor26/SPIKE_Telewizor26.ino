 //***********************************************************************************************************************************************
//**                                                         RAZMASYNTH TELEWIZOR 26' 
//**                                                     (c) Benoit Bender & Kévin Tkac 2016/2026
//**                                                    
//**
//***********************************************************************************************************************************************

// TELEWIZOR 26' REMIX (December 2026): an alternate pattern library, shared with Razmasynth's permission.
// This is not the official Razmasynth firmware. New and reworked patterns by SPIKE the Percussionist (marked "SPIKE" below);
// the original firmware and the other patterns are by Razmasynth.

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
#include "POINT.h"
#include "VIPER.h"
#include "VIPERBLACK.h"
#include "LOGOREMIX.h"   // SPIKE 2026-12-23: in place of LOGOVECTOR (the "FR-4" lettering)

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
pinMode(samplePin, INPUT_PULLUP);
pinMode(menuPin, INPUT_PULLUP);

// Entrée Eurorack inchangée : ne pas activer son pull-up ici.
pinMode(trigIn, INPUT);

  //initialisation de la bibliothèque TV: NTSC ou PAL
  // TV.begin(PAL,120,96);

  TV.begin(NTSC,120,96);                                     //°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°°Reso changée NTSC 120,96

  intro(); //Appelle de la fonction ""intro"                                                                                            °°°INTRO°°°

  //pour l'oscilloscope sur DU fonction cleargraph et drawscale enlevé. Cleargraph remplacé par fonction blackscreen du debug switch

  //selection du pattern de démarrage en EEPROM
  variable_couleur = EEPROM.read(0);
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

  switch(variable_couleur)
  {
    case 0:

      vectorHorizonRoom();

      break;

    case 1:

      oscilloscopeH();   // SPIKE 2026-12-21: the new oscilloscope (H); the old one, oscilloscope(), is no longer called

      break;

  case 2:

    vectorHorizon();

    break;

  case 3:

   Brett1();
    
    break;

  // SPIKE 2026-12-20: the three Brett1 variations, right after Brett1
  case 4:
    brettDrift();
    break;

  case 5:
    brettKaleido();
    break;

  case 6:
    brettGeo();
    break;

  case 7:
    vipersMarkII();

    break;

  // SPIKE 2026-12-20: the two Viper variations, right after vipersMarkII
  case 8:
    hyperspace();
    break;

  case 9:
    landing();
    break;

  case 10:

    ruleAutomaton();   // SPIKE 2026-12-21


    break;

  case 11:

     warp();

    break;


  case 12:

    ligneA();

    break;

   case 13:


     snake();

    break;   
    
  case 14:

  PointJPQuadrachromic();

    break;    
    
  case 15:

    // PointJPSolo(); remplacé par Gros pixels
    
      GrosPixels();

    break;
    
  case 16:


   // Point2(); remplacé par perspective
  
//perspective();
     derezzed();

    break;   
    
    
  case 17:

   Point3();
  

    break;

  case 18:

    canyon(); // était un doublon de ligneA() (déjà en case 8) -- remplacé par le portage HDI


    break;
 
  case 19:
 
    ligneB();
  

    break;
    
     case 20:
 
    circuitTrace();  // SPIKE: replaces vecteurY
  

    break; 
    
     case 21:

    tenPointAlgorythme();


    break;

  case 22:

    matrixRain();

    break;

  case 23:

    bounce();       // SPIKE 2026-12-20

    break;

  case 24:

    gameOfLife();   // SPIKE 2026-12-20

    break;

  case 25:
    rasterBars();   // SPIKE 2026-12-21
    break;

  case 26:
    flames();       // SPIKE 2026-12-21
    break;

  case 27:
    lightning();    // SPIKE 2026-12-21
    break;

  case 28:
    sand();         // SPIKE 2026-12-21
    break;

  case 29:
    orbits();       // SPIKE 2026-12-21
    break;

  case 30:
    swarm();        // SPIKE 2026-12-21
    break;


  default:
    // Pas normal, on repart au début
    variable_couleur = 0;
  }

  showPatternNumber(); // SPIKE: the number in the corner after a MENU press
}


// SPIKE 2026-12-20: the pattern number in the top-left corner for about 1.2 s after MENU, then erased.
// Drawn pixel by pixel from a tiny 3x5 font (TVout's print used too much of the Nano's little stack and
// killed the video). Each digit = 15 bits, rows top to bottom, 3 bits a row (bit 2 = left pixel).
const uint16_t digits3x5[10] PROGMEM = {
  0x7B6F, 0x2C97, 0x73E7, 0x72CF, 0x5BC9, 0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF
};

void drawDigit3x5(uint8_t x, uint8_t d)
{
  const uint16_t bits = pgm_read_word(&digits3x5[d]);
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

    TV.delay_frame(5); 
  }
  for (unsigned char i = 0; i < (TV.vres() - l)/2; i++) {
    TV.bitmap((TV.hres() - w)/2,i,LOGORAZ);

    TV.delay_frame(5); //              Descente Logo

  }

  TV.delay_frame(100);


 TV.bitmap(7,60,LOGOREMIX);   // SPIKE 2026-12-23: REMIX (was FR-4)

  TV.delay_frame(200);

  TV.clear_screen();
}


//                                                      Oscilloscope 
//.........................................................................................................................................
//******************************************************************************************************************************************


/*
Oscilloscope Sub program based on the excellent work from Juerg Wullschleger:
 
 TVout-Oscilloscope, v1.1
 
 Lets you display the voltage on analog pin A0 on your TV using the TVout Library.
 
 It displays the average, the minimal and the maximal voltage, and the sampling
 frequency. 100 sample points are displayed.
 
 The maximal sampling frequency is about 140kHz (on an Arduino Uno). Note that at higher
 frequencies, the measurement is less accurate.
 
 Add a button to digital pin 2 to scale the voltage range, and to digital pin 3
 to scale the sample range.
 
 
 v1.1: increased the max. sampling frequency from about 8kHz to about 140kHz.
 (Code to read analog input fast is based on code by Anatoly Kuzmenko.)
 
 
 (c) Juerg Wullschleger 2011.
 
 http://creativecommons.org/licenses/by/3.0/
 */






//************************************************************************************************************************************************************************************************
//**
//**                    SPIKE 2026-12-21: OSCILLOSCOPE H (mock-ups/oscilloscope_variations.html, card H)
//**
//**  One joined line across all 120 px on a dot grid. Auto-fit: the last sweep's lowest and highest values fill the
//**  screen, so a small LFO looks as big as a full-range one. FX tapped = next timebase (14 steps, then back to the
//**  fastest); FX held = freeze the picture. Trig low = black.
//**  Fast timebases (0..7): 102 samples in one burst into data[] (the buffer lectureADC already uses: no new RAM),
//**  started on a rising edge through the middle, then the whole trace is redrawn after the next frame.
//**  Slow timebases (8..13), for LFOs: a beam scans left to right a point at a time, erasing just ahead of itself,
//**  so the loop (and the MENU button) never waits for a whole sweep. Slowest sweep: about 2.7 s.
//**  Timing counts video frames (display.frames, 60 a second): Arduino's millis() is off (timer0 is reprogrammed in
//**  setup), and TV.millis() pulls in ~900 bytes of floating-point maths.
//**
//************************************************************************************************************************************************************************************************
#define SCOPE_FAST 8                                                   // timebases 0..7 = readFast speeds -4..3
#define SCOPE_TBS 14                                                   // 8 fast + 6 slow
const uint8_t scopeScan[SCOPE_TBS - SCOPE_FAST] PROGMEM = {4, 8, 16, 32, 64, 255};  // slow: readings averaged per point
#define scopeLo minValue                                               // auto-fit range (ADC numbers): reuses lectureADC's
#define scopeHi maxValue                                               // min/max (they're reset there anyway), saves 4 bytes of RAM

uint8_t scopeY(int v)                                                  // ADC -> screen row 2..93, auto-fit
{
  int lo = scopeLo, hi = scopeHi;
  if (hi - lo < 64) { const int m = (lo + hi) >> 1; lo = m - 32; hi = m + 32; }  // a flat input stays a flat line
  long y = 93 - ((long)(v - lo) * 91) / (hi - lo);
  if (y < 2) y = 2;
  if (y > 93) y = 93;
  return (uint8_t)y;
}

uint8_t scopeX(uint8_t i) { return (uint8_t)(((uint16_t)i * 119) / (graphWidth - 1)); }   // sample 0..101 -> x 0..119

void scopeGridColumn(uint8_t x) { if (x % 12 == 0) for (uint8_t y = 0; y < 96; y += 12) TV.set_pixel(x, y, 1); }

void oscilloscopeH()
{
  static uint8_t tb = 0;                         // starts on the fastest, like the old one
  static boolean fxDown = false;
  static unsigned long fxT = 0;                 // the frame FX went down on
  static uint8_t scanI = 0, prevY = 48;
  static int sweepLo = 1023, sweepHi = 0;

  // FX: held more than 0.4 s = freeze; a shorter tap = next timebase (on release)
  if (digitalRead(samplePin) == LOW)
  {
    if (!fxDown) { fxDown = true; fxT = display.frames; }
    if (display.frames - fxT > 24) { TV.delay_frame(1); return; }   // held 0.4 s: freeze
  }
  else if (fxDown)
  {
    fxDown = false;
    if (display.frames - fxT <= 24)
    {
      tb = (tb + 1) % SCOPE_TBS;
      scanI = 0; sweepLo = 1023; sweepHi = 0;
      scopeLo = 0; scopeHi = 1023;
      TV.clear_screen();
    }
  }

  if (digitalRead(trigIn) == LOW) { TV.delay_frame(1); TV.clear_screen(); return; }

  if (tb < SCOPE_FAST)                           // ---- fast: burst, then redraw the whole screen
  {
    const int speed = (int)tb - 4;
    waitFor(speed, (scopeLo + scopeHi) >> 1);
    readFast(speed);
    int lo = 1023, hi = 0;
    for (uint8_t i = 0; i < graphWidth; i++) { const int d = data[i] << 2; if (d < lo) lo = d; if (d > hi) hi = d; }
    scopeLo = lo; scopeHi = hi;
    TV.delay_frame(1);
    TV.clear_screen();
    for (uint8_t x = 0; x < 120; x += 12) scopeGridColumn(x);
    uint8_t py = scopeY(data[0] << 2);
    for (uint8_t i = 1; i < graphWidth; i++)
    {
      const uint8_t y = scopeY(data[i] << 2);
      TV.draw_line(scopeX(i - 1), py, scopeX(i), y, 1);
      py = y;
    }
  }
  else                                           // ---- slow: the scanning beam, about one frame's worth a call
  {
    const uint8_t n = pgm_read_byte(&scopeScan[tb - SCOPE_FAST]);
    const unsigned long t0 = display.frames;
    do
    {
      long sum = 0;
      initADC(1);
      ADCSRA |= (1 << ADSC);
      for (uint8_t k = 0; k < n; k++)
      {
        while (!(ADCSRA & 0x10));
        int v = ADCL;
        v += (ADCH << 8);
        ADCSRA |= (1 << ADSC);
        sum += v;
      }
      resetADC();

      const int v = sum / n;
      if (v < sweepLo) sweepLo = v;
      if (v > sweepHi) sweepHi = v;
      const uint8_t y = scopeY(v);
      const uint8_t x = scopeX(scanI);
      const uint8_t x0 = scanI ? scopeX(scanI - 1) + 1 : 0;
      const uint8_t xe = (x < 115) ? x + 4 : 119;                    // erase a little gap ahead of the beam
      for (uint8_t c = x0; c <= xe; c++) { TV.draw_column(c, 0, 95, 0); scopeGridColumn(c); }
      if (scanI) TV.draw_line(x0 - 1, prevY, x, y, 1); else TV.set_pixel(0, y, 1);
      prevY = y;

      if (++scanI >= graphWidth)                                      // end of the sweep: new auto-fit
      {
        scanI = 0;
        scopeLo = sweepLo; scopeHi = sweepHi;
        sweepLo = 1023; sweepHi = 0;
      }
    }
    while (display.frames == t0);                 // until the next frame starts
  }
  showPatternNumber();
}




//                                                         Le commutateur pour bouton Poussoir Menu       
//..........................................................................................................................................
//******************************************************************************************************************************************
void BoutonPoussoir()
{
  const uint8_t lectureBPcouleur = digitalRead(menuPin);

  // INPUT_PULLUP :
  // LOW = bouton appuyé
  // HIGH = bouton relâché

  if ((memoireBoutonCouleur == LOW) && (lectureBPcouleur == LOW))
  {
    // Premier passage pendant l’appui.
    memoireBoutonCouleur = HIGH;
    fm_BoutonCouleur = HIGH;
  }
  else if (lectureBPcouleur == HIGH)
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

    if (variable_couleur > 30) // SPIKE: the last pattern's number (was 22 in the original)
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

//**
//************************************************************************************************************************************************************************************************

//                                                              Patterns

//************************************************************************************************************************************************************************************************

//***************************************************************************************************************************

//                                                           Circuit Trace (SPIKE 2026-12-20, replaces vecteurY)
//.........................................................................................................................................
//  mock-ups/vecteurY_variations.html card C. vecteurY's idea made to work: trigs take turns between a sideways
//  move (x = CV) and an up-down move (y = CV), so the pen draws right-angle traces like a circuit board, with a
//  3x3 pad at each corner. 27 black specks a frame fade old traces (SPIKE: 3x the mock-up's first fade).
//  CV 26..54 (SPIKE's LFO, as in landing) spans the whole screen. No trig for 2 s -> steps by itself ~4 a second.
//  FX = clear (as vecteurY did).
//******************************************************************************************************************************************

void circuitTrace()
{
  static uint8_t px = 60, py = 48, idle = 0, tick = 0;
  static boolean horiz = true, lastTrig = HIGH;
  static uint16_t r = 0xACE1;                                   // a quick random for the specks (random() is slow)

  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW)
  {
    TV.clear_screen();
  }
  else
  {
    for (uint8_t k = 0; k < 27; k++)                            // the fade
    {
      r ^= r << 7; r ^= r >> 9; r ^= r << 8;
      TV.set_pixel((r & 0xFF) % 120, (r >> 8) % 96, 0);
    }

    const boolean t = digitalRead(trigIn);
    boolean go = (t == LOW && lastTrig == HIGH);                // a trig edge, like vecteurY
    lastTrig = t;
    if (go) idle = 0;
    else
    {
      if (idle < 120) idle++;
      else if (((++tick) & 15) == 0) go = true;                 // nothing patched: step by itself
    }

    if (go)
    {
      const uint8_t c = (v < 26) ? 0 : (v > 54) ? 28 : v - 26;  // 0 .. 28
      uint8_t x = px, y = py;
      if (horiz) x = 2 + (uint8_t)(((uint16_t)c * 115) / 28);  // 2 .. 117
      else       y = 2 + (uint8_t)(((uint16_t)c * 91) / 28);   // 2 .. 93
      TV.draw_line(px, py, x, y, 1);
      for (uint8_t j = 0; j < 3; j++)                           // the pad
        for (uint8_t i = 0; i < 3; i++) TV.set_pixel(x - 1 + i, y - 1 + j, 1);
      px = x; py = y; horiz = !horiz;
    }
  }
  showPatternNumber();
  TV.delay_frame(1);
}




//                                                                Vector Horizon -Send Gate to Trig, CV to move the path, A button turn black the screen
//.........................................................................................................................................
//******************************************************************************************************************************************

void vectorHorizon()
{
  //    variables locales
  //......................

  uint8_t x;
  uint8_t y;
  uint8_t tempsDaffichage;


  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();


  //                 assignation de la lecture aDC 
  //..................................................................................
  //lie l'ADC et renvoie en valeur entre 0 et 16
  uint8_t Value= ( (  (int)avgValue >> 4 )  );
  tempsDaffichage = Value;
  if (tempsDaffichage < 3)
  {
    tempsDaffichage = 2;
  }
 
 

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
   
     // TV.invert(); //Invert the data on the screen. ;
   TV.clear_screen(); //imprime un cache noir pour réinitialiser l'affichage
          modeVector = 0; //remet à zéro le switch case

  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern:

  {
  //  blackScreen = digitalRead(trigIn);

   // if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

      //          pattern
      //............................

int xA= 0;
int xB= 119;

  int x1 = 50;
  int y1= 30;
  int x2= 50;
  int y2= 30; 
  



                                     //modeVector **********************************  ************** *******************
//int modeVector = 0; // pour le switch case de Vector
//int valVector = 0; //  HIGH/LOW Status
//int butStateVector = 0; // Last Button State
//int modeStateVector = 0; // Last Mode State



valVector = digitalRead(trigIn);

  // If we see a change in button state, increment mode value
 if (valVector != butStateVector && valVector == LOW){
 modeVector++;
 }
 
 butStateVector = valVector; // Keep track of most recent button state
 
 // No need to keep setting pins *every* loop
 if (modeStateVector != modeVector){
 
 // If no keys have been pressed yet don't execute the switch code below if (mode != 0) 
   
 switch ( modeVector ) {   


 default:
 modeVector = 0;
 // Mode par defaut à l'initialisation, c'est à dire quand la valeur de l'int "mode" est à 0
 //TV.clear_screen(); //imprime un cache noir pour réinitialiser l'affichage

          
// break;
 
 case 1:
 
 modeVector = 1;  // Mode 1 par défault dès premier appui sur Switch
    x1= x1+ Value/2;
    x2= x2+ Value/2;
  TV.draw_line(xA,y1,x2-8,y2,WHITE);                                //Horizon fixe
      TV.draw_line(x1-8,y1,x2-8,y2+8,WHITE);
           TV.draw_line(x1 -8,y1+8,x2+8,y2+8,WHITE);
                TV.draw_line(x1 +8,y1+8,x2+8,y2,WHITE);
                      TV.draw_line(x1 +8,y1,xB,y2,WHITE);
                      


 break;


case 2:
    x1= x1+ Value/2;
    x2= x2+ Value/2;
  TV.draw_line(xA,y1+4,x2-12,y2+4,WHITE);                               //y+4
      TV.draw_line(x1-12,y1+4,x2-12,y2+12,WHITE);
           TV.draw_line(x1 -12,y1+12,x2+12,y2+12,WHITE);
                TV.draw_line(x1 +12,y1+12,x2+12,y2+4,WHITE);
                      TV.draw_line(x1 +12,y1+4,xB,y2+4,WHITE);
                      
 break;

 case 3:
    x1= x1+ Value/2;
    x2= x2+ Value/2;
  TV.draw_line(xA,y1+10,x2-16,y2+10,WHITE);                               //y+4+2
      TV.draw_line(x1-16,y1+10,x2-16,y2+18,WHITE);
           TV.draw_line(x1 -16,y1+18,x2+16,y2+18,WHITE);
                TV.draw_line(x1 +16,y1+18,x2+16,y2+10,WHITE);
                      TV.draw_line(x1 +16,y1+10,xB,y2+10,WHITE); 
                      

 break;
 
 case 4:
    x1= x1+ Value/2;
    x2= x2+ Value/2;
  TV.draw_line(xA,y1+18,x2-22,y2+18,WHITE);                               //4+4 x-2/+2
      TV.draw_line(x1-22,y1+18,x2-22,y2+26,WHITE);
           TV.draw_line(x1 -22,y1+26,x2+22,y2+26,WHITE);
                TV.draw_line(x1 +22,y1+26,x2+22,y2+18,WHITE);
                      TV.draw_line(x1 +22,y1+18,xB,y2+18,WHITE); 
     
 break;
 
  case 5:
    x1= x1+ Value/2;
    x2= x2+ Value/2;
  TV.draw_line(xA,y1+28,x2-28,y2+28,WHITE);                               //+4+6 x+4
      TV.draw_line(x1-28,y1+28,x2-28,y2+36,WHITE);
           TV.draw_line(x1 -28,y1+36,x2+28,y2+36,WHITE);
                TV.draw_line(x1 +28,y1+36,x2+28,y2+28,WHITE);
                      TV.draw_line(x1 +28,y1+28,xB,y2+28,WHITE); 
     
 break;
 
  case 6:
    x1= x1+ Value/2;
    x2= x2+ Value/2;
  TV.draw_line(xA,y1+40,x2-34,y2+40,WHITE);                               //+4+8 x+6
      TV.draw_line(x1-34,y1+40,x2-34,y2+48,WHITE);
           TV.draw_line(x1 -34,y1+48,x2+34,y2+48,WHITE);
                TV.draw_line(x1 +34,y1+48,x2+34,y2+40,WHITE);
                      TV.draw_line(x1 +34,y1+40,xB,y2+40,WHITE);
                      
     
 break;
 
  case 7:
    x1= x1+ Value/2;
    x2= x2+ Value/2;
  TV.draw_line(xA,y1+54,x2-40,y2+54,WHITE);                               //+4+10 x+8
      TV.draw_line(x1-40,y1+54,x2-40,y2+62,WHITE);
           TV.draw_line(x1 -40,y1+62,x2+40,y2+62,WHITE);
                TV.draw_line(x1 +40,y1+62,x2+40,y2+54,WHITE);
                      TV.draw_line(x1 +40,y1+54,xB,y2+54,WHITE);
     
 break;

  case 8:
TV.clear_screen(); //imprime un cache noir pour réinitialiser l'affichage

     
 break;




 } // end switch

 } // end of "if mode = 1" check

}


  }


  //reinitialisation de la variable
  //................................
  //quand on atteint deux fois le temps d'affichage on reinitialise
  if (compteurISRglobal >=  (tempsDaffichage<<1) )
  {
    compteurISRglobal = 0;
  }

}



//                                                                Vector Horizon Room -Send Gate to Trig
//.........................................................................................................................................
//******************************************************************************************************************************************

void vectorHorizonRoom()
{
  //    variables locales
  //......................


  uint8_t tempsDaffichage;


  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();


  //                 assignation de la lecture aDC 
  //..................................................................................
  //lie l'ADC et renvoie en valeur entre 0 et 16
  uint8_t Value= ( (  (int)avgValue >> 4 )  );
  tempsDaffichage = Value;
  if (tempsDaffichage < 3)
  {
    tempsDaffichage = 2;
  }
  
{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
   // TV.clear_screen(); //imprime un cache noir pour réinitialiser l'affichage
          modeVector = 0; //remet à zéro le switch case
    
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern:

  {

      //          pattern
      //............................
   //   x= random ( hRes) ;
   //  y= random ( vRes );  
      
   int x1 = 60;
  int y1= 30;
  int x2= 60;
  int y2= 30;     

      
        TV.shift(2,0); 

                                     //modeVector **********************************  ************** *******************
//int modeVector = 0; // pour le switch case de Vector
//int valVector = 0; // Pin 13 HIGH/LOW Status
//int butStateVector = 0; // Last Button State
//int modeStateVector = 0; // Last Mode State

valVector = digitalRead(trigIn);

 TV.draw_line(x1-60,y1-2,x2-6,y2-2,WHITE);                                //Horizon fixe
      TV.draw_line(x1-6,y1-2,x2-6,y2+6,WHITE);
           TV.draw_line(x1 -6,y1+6,x2+6,y2+6,WHITE);
                TV.draw_line(x1 +6,y1+6,x2+6,y2-2,WHITE);
                      TV.draw_line(x1 +6,y1-2,x2+60,y2-2,WHITE);

 TV.draw_line(x1-60,y1,x2-8,y2,WHITE);                                //Horizon fixe
      TV.draw_line(x1-8,y1,x2-8,y2+8,WHITE);
           TV.draw_line(x1 -8,y1+8,x2+8,y2+8,WHITE);
                TV.draw_line(x1 +8,y1+8,x2+8,y2,WHITE);
                      TV.draw_line(x1 +8,y1,x2+60,y2,WHITE);
                   
  TV.draw_line(x1-60,y1+4,x2-12,y2+4,WHITE);                               //y+4
      TV.draw_line(x1-12,y1+4,x2-12,y2+12,WHITE);
           TV.draw_line(x1 -12,y1+12,x2+12,y2+12,WHITE);
                TV.draw_line(x1 +12,y1+12,x2+12,y2+4,WHITE);
                      TV.draw_line(x1 +12,y1+4,x2+60,y2+4,WHITE);
            
  TV.draw_line(x1-60,y1+10,x2-16,y2+10,WHITE);                               //y+4+2
      TV.draw_line(x1-16,y1+10,x2-16,y2+18,WHITE);
           TV.draw_line(x1 -16,y1+18,x2+16,y2+18,WHITE);
                TV.draw_line(x1 +16,y1+18,x2+16,y2+10,WHITE);
                      TV.draw_line(x1 +16,y1+10,x2+60,y2+10,WHITE);                      

  TV.draw_line(x1-60,y1+18,x2-22,y2+18,WHITE);                               //4+4 x-2/+2
      TV.draw_line(x1-22,y1+18,x2-22,y2+26,WHITE);
           TV.draw_line(x1 -22,y1+26,x2+22,y2+26,WHITE);
                TV.draw_line(x1 +22,y1+26,x2+22,y2+18,WHITE);
                      TV.draw_line(x1 +22,y1+18,x2+60,y2+18,WHITE);                      
                      
  TV.draw_line(x1-60,y1+28,x2-28,y2+28,WHITE);                               //+4+6 x+4
      TV.draw_line(x1-28,y1+28,x2-28,y2+36,WHITE);
           TV.draw_line(x1 -28,y1+36,x2+28,y2+36,WHITE);
                TV.draw_line(x1 +28,y1+36,x2+28,y2+28,WHITE);
                      TV.draw_line(x1 +28,y1+28,x2+60,y2+28,WHITE); 

  TV.draw_line(x1-60,y1+40,x2-34,y2+40,WHITE);                               //+4+8 x+6
      TV.draw_line(x1-34,y1+40,x2-34,y2+48,WHITE);
           TV.draw_line(x1 -34,y1+48,x2+34,y2+48,WHITE);
                TV.draw_line(x1 +34,y1+48,x2+34,y2+40,WHITE);
                      TV.draw_line(x1 +34,y1+40,x2+60,y2+40,WHITE);

  TV.draw_line(x1-60,y1+54,x2-40,y2+54,WHITE);                               //+4+10 x+8
      TV.draw_line(x1-40,y1+54,x2-40,y2+62,WHITE);
           TV.draw_line(x1 -40,y1+62,x2+40,y2+62,WHITE);
                TV.draw_line(x1 +40,y1+62,x2+40,y2+54,WHITE);
                      TV.draw_line(x1 +40,y1+54,x2+60,y2+54,WHITE);

  // If we see a change in button state, increment mode value
 if (valVector != butStateVector && valVector == LOW){
 modeVector++;
 }
 
 butStateVector = valVector; // Keep track of most recent button state
 
 // No need to keep setting pins *every* loop
 if (modeStateVector != modeVector){
 
 // If no keys have been pressed yet don't execute the switch code below if (mode != 0) 
   
 switch ( modeVector ) {   


 default:
 modeVector = 0;
 // Mode par defaut à l'initialisation, c'est à dire quand la valeur de l'int "mode" est à 0
          
 break;
 
 case 1:
 
 modeVector = 1;  // Mode 1 par défault dès premier appui sur Switch

  TV.draw_line(x1-60,y1,x2-8,y2,BLACK);                                //Horizon fixe
      TV.draw_line(x1-8,y1,x2-8,y2+8,BLACK);
           TV.draw_line(x1 -8,y1+8,x2+8,y2+8,BLACK);
                TV.draw_line(x1 +8,y1+8,x2+8,y2,BLACK);
                      TV.draw_line(x1 +8,y1,x2+60,y2,BLACK);

 break;


case 2:

  TV.draw_line(x1-60,y1+4,x2-12,y2+4,BLACK);                               //y+4
      TV.draw_line(x1-12,y1+4,x2-12,y2+12,BLACK);
           TV.draw_line(x1 -12,y1+12,x2+12,y2+12,BLACK);
                TV.draw_line(x1 +12,y1+12,x2+12,y2+4,BLACK);
                      TV.draw_line(x1 +12,y1+4,x2+60,y2+4,BLACK);

break;
 
 case 3:

  TV.draw_line(x1-60,y1+10,x2-16,y2+10,BLACK);                               //y+4+2
      TV.draw_line(x1-16,y1+10,x2-16,y2+18,BLACK);
           TV.draw_line(x1 -16,y1+18,x2+16,y2+18,BLACK);
                TV.draw_line(x1 +16,y1+18,x2+16,y2+10,BLACK);
                      TV.draw_line(x1 +16,y1+10,x2+60,y2+10,BLACK); 
 break;
 
 case 4:

  TV.draw_line(x1-60,y1+18,x2-22,y2+18,BLACK);                               //4+4 x-2/+2
      TV.draw_line(x1-22,y1+18,x2-22,y2+26,BLACK);
           TV.draw_line(x1 -22,y1+26,x2+22,y2+26,BLACK);
                TV.draw_line(x1 +22,y1+26,x2+22,y2+18,BLACK);
                      TV.draw_line(x1 +22,y1+18,x2+60,y2+18,BLACK); 
     
 break;
 
  case 5:

  TV.draw_line(x1-60,y1+28,x2-28,y2+28,BLACK);                               //+4+6 x+4
      TV.draw_line(x1-28,y1+28,x2-28,y2+36,BLACK);
           TV.draw_line(x1 -28,y1+36,x2+28,y2+36,BLACK);
                TV.draw_line(x1 +28,y1+36,x2+28,y2+28,BLACK);
                      TV.draw_line(x1 +28,y1+28,x2+60,y2+28,BLACK); 
     
 break;
 
  case 6:

  TV.draw_line(x1-60,y1+40,x2-34,y2+40,BLACK);                               //+4+8 x+6
      TV.draw_line(x1-34,y1+40,x2-34,y2+48,BLACK);
           TV.draw_line(x1 -34,y1+48,x2+34,y2+48,BLACK);
                TV.draw_line(x1 +34,y1+48,x2+34,y2+40,BLACK);
                      TV.draw_line(x1 +34,y1+40,x2+60,y2+40,BLACK);
     
 break;
 
  case 7:

  TV.draw_line(x1-60,y1+54,x2-40,y2+54,BLACK);                               //+4+10 x+8
      TV.draw_line(x1-40,y1+54,x2-40,y2+62,BLACK);
           TV.draw_line(x1 -40,y1+62,x2+40,y2+62,BLACK);
                TV.draw_line(x1 +40,y1+62,x2+40,y2+54,BLACK);
                      TV.draw_line(x1 +40,y1+54,x2+60,y2+54,BLACK);
     
 break;

 } // end switch


 } // end of "if mode = 1" check

}

  }


  //reinitialisation de la variable
  //................................
  //quand on atteint deux fois le temps d'affichage on reinitialise
  if (compteurISRglobal >=  (tempsDaffichage<<1) )
  {
    compteurISRglobal = 0;
  }

}

// SPIKE 2026-12-20: Point() removed: too simple (SPIKE), to be replaced

 
//                                                           POINT 3
//.........................................................................................................................................
//******************************************************************************************************************************************

void Point3()

{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes= TV.vres();
  const uint8_t xMilieu = hRes >> 1 ;  
  const uint8_t yMilieu = vRes >> 2 ;  
  const uint8_t blanc = 1;

  uint8_t xB;

  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();



  //                 assignation de la lecture aDC 
  //..................................................................................
  //lie l'ADC et renvoie en valeur entre 0 et 128
  uint8_t Value= ( (  (int)avgValue >> 4 )  );
  if (Value >= ( vRes - 5) )
  {
    Value = ( vRes - 5 );
  }
  if (Value <= 3)
  {
    Value = 3;
  } 

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
    // TV.clear_screen(); //imprime un cache noir 
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:


  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:


      //          pattern
      //............................

     TV.bitmap(0,0,POINT); //imprime une ligne "POINT"
         TV.bitmap(2,3,POINT); //imprime une ligne "POINT"

        TV.bitmap(2,93,POINT); //imprime une ligne "POINT"

        TV.draw_line(0, Value+40, 118, Value+40, blanc); 

          TV.shift(1,0);
    } 
    else {    // et si condition de trig Input Low n'est pas remplie:

      TV.clear_screen(); //imprime un cache noir au dessus du Viper 

    }
  }

}
//accolade de samplepin
 }
 
//                                                                ligneA
//.........................................................................................................................................
//******************************************************************************************************************************************

void ligneA()
{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes= TV.vres();
  const uint8_t xMilieu = hRes >> 1 ;
  const uint8_t yMilieu = vRes >> 1 ;
  const uint8_t blanc = 1;
  const uint8_t noir =0;
  uint8_t x;
  uint8_t y;
  uint8_t tempsDaffichage;
  static uint8_t premiereFois = 1;

  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();



  //                 assignation de la lecture aDC 
  //..................................................................................
  //lie l'ADC et renvoie en valeur entre 0 et 16
  uint8_t Value= ( (  (int)avgValue >> 4 )  );
  tempsDaffichage = Value;
  if (tempsDaffichage < 3)
  {
    tempsDaffichage = 2;
  }

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
    // TV.clear_screen(); //imprime un cache noir 
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:




  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

      //          pattern
      //............................
      x= random ( hRes) ;
      y= random ( vRes );


      if (compteurISRglobal<tempsDaffichage)
      {   
     //   TV.draw_line(xMilieu,yMilieu,x,y,2);
          TV.draw_line(xMilieu,Value+10,x,Value+10,2);


        //TV.draw_line(xMilieu,yMilieu,x,y,noir);

      }
      else
      {
        //desaffichage
        //draw_circle(x,y,radius,color,fillcolor)    ATTENTION a ne pas dépasser un radius de plus de 50

        // SPIKE 2026-12-20: radius kept <= 44 (was up to 52: centre y 48 +/- 52 ran off the 96-row screen, and
        // TVout's circles don't check edges, so it wrote into other memory and could kill the video / MENU).
        // The top and bottom strips the big circles reached are cleared with two rectangles instead.
        for (uint8_t i = 0 ; i<12; i++)
        {
          TV.draw_circle(xMilieu,yMilieu,i<<2,0,0);
        }
        TV.draw_rect(0, 0, 119, 3, 0, 0);
        TV.draw_rect(0, 92, 119, 3, 0, 0);
      }

    } 
    else {    // et si condition de trig Input Low n'est pas remplie:

      TV.clear_screen(); //imprime un écran noir pour simuler Gate IN
    }
  }


  //reinitialisation de la variable
  //................................
  //quand on atteint deux fois le temps d'affichage on reinitialise
  if (compteurISRglobal >=  (tempsDaffichage<<1) )
  {
    compteurISRglobal = 0;
  }

}
//accolade de samplepin
 }

//                                                                ligneB
//.........................................................................................................................................
//******************************************************************************************************************************************

void ligneB()
{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes= TV.vres();
  const uint8_t xMilieu = hRes >> 1 ;
  const uint8_t yMilieu = vRes >> 1 ;
  const uint8_t blanc = 1;
  const uint8_t noir =0;
  uint8_t x;
  uint8_t y;
  uint8_t tempsDaffichage;
  static uint8_t premiereFois = 1;

  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();



  //                 assignation de la lecture aDC 
  //..................................................................................
  //lie l'ADC et renvoie en valeur entre 0 et 16
  uint8_t Value= ( (  (int)avgValue >> 4 )  );
  tempsDaffichage = Value;
  if (tempsDaffichage < 3)
  {
    tempsDaffichage = 2;
  }

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
    // TV.clear_screen(); //imprime un cache noir 
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:



  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

      //          pattern
      //............................
      x= random ( hRes) ;
      y= random ( vRes );


      if (compteurISRglobal<tempsDaffichage)
      {   
     //   TV.draw_line(xMilieu,yMilieu,x,y,2);
          TV.draw_line(xMilieu,Value+10,x,Value+10,2);
          
     //     TV.draw_rect(10,y,100,Value,blanc); //draw_rect(x0,y0,width,height,color)

        //TV.draw_line(xMilieu,yMilieu,x,y,noir);

      }
      else
      {
        //desaffichage
        //draw_circle(x,y,radius,color,fillcolor)    ATTENTION a ne pas dépasser un radius de plus de 50

        for (uint8_t i = 0 ; i<14; i++)
        {
     //     TV.draw_circle(xMilieu,yMilieu,i<<2,0,0);
     
    //           TV.draw_rect(10,y,100,Value,noir); //draw_rect(x0,y0,width,height,color)
          
       TV.shift(1,1) ;   
          
          
        }
      }

    } 
    else {    // et si condition de trig Input Low n'est pas remplie:

      TV.clear_screen(); //imprime un écran noir pour simuler Gate IN
    }
  }


  //reinitialisation de la variable
  //................................
  //quand on atteint deux fois le temps d'affichage on reinitialise
  if (compteurISRglobal >=  (tempsDaffichage<<1) )
  {
    compteurISRglobal = 0;
  }

}
//accolade de samplepin
 }
//                                                        derezzed 
//..........................................................................................................................................          **********      **********
//******************************************************************************************************************************************                  **********

void derezzed()
{

  //      variables locales
  //................................
  //couleur d'affichage
  const uint8_t blanc = 1;
  const uint8_t noir = 0 ;

  //donne la résolution vertical
  const uint8_t resoVertical= TV.vres();

  //fixe l'abcsisse des segments de droite
  const uint8_t x0 = 0;
  const uint8_t x1 = 120;
  const uint8_t horizon = 40;
  const uint8_t ValueHorizonMove  = ((int)avgValue/40);
  const uint8_t ValHorMov  = ((int)avgValue/30);





{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
    // TV.clear_screen(); //imprime un cache noir 
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:

  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans: *************** *************** ***************

     TV.draw_line(0,38,118,38,blanc); //Ligne d'horizon blanche
     
//      Réinitialisation de l'affichage:
  TV.clear_screen(); //imprime un cache noir pour réinitialiser l'affichage

  TV.draw_line(0,38,120,38,blanc); //Ligne d'horizon blanche

       //      affichage de la perspective façon Grille de Tron
      //.................................
 
     
     TV.draw_line((43+ValueHorizonMove),horizon-1,33,96,blanc);  
     TV.draw_line((57+ValueHorizonMove),horizon-1,87,96,blanc);   
           TV.draw_line(24+ValueHorizonMove,horizon-1,0,96,blanc);  
           TV.draw_line(76+ValueHorizonMove,horizon-1,120,96,blanc);
                TV.draw_line(7+ValueHorizonMove,horizon-1,0,52,blanc);  
                TV.draw_line(93+ValueHorizonMove,horizon-1,120,52,blanc); 
                

           // Montagne derezzed   
         
         TV.draw_line(-6+ValHorMov,horizon-3, 0+ValHorMov,horizon-7,blanc);
                 TV.draw_line(0+ValHorMov,horizon-7, 6+ValHorMov,horizon-3,blanc);

                TV.draw_line(14+ValHorMov,horizon-3, 22+ValHorMov,horizon-10,blanc);
                 TV.draw_line(22+ValHorMov,horizon-10, 28+ValHorMov,horizon-3,blanc);
                 
                  TV.draw_line(22+ValHorMov,horizon-10, 30+ValHorMov,horizon-10,blanc);
                  TV.draw_line(30+ValHorMov,horizon-10, 40+ValHorMov,horizon-17,blanc);
                    TV.draw_line(40+ValHorMov,horizon-17, 46+ValHorMov,horizon-12,blanc);
                   
                     TV.draw_line(46+ValHorMov,horizon-12, 46+ValHorMov,horizon-10,blanc);
                     TV.draw_line(46+ValHorMov,horizon-10, 52+ValHorMov,horizon-3,blanc);
              
                     TV.draw_line(46+ValHorMov,horizon-12, 58+ValHorMov,horizon- 24,blanc);
                            TV.draw_line(58+ValHorMov,horizon-24, 64+ValHorMov,horizon- 10,blanc);
                               TV.draw_line(64+ValHorMov,horizon-10, 76+ValHorMov,horizon- 3,blanc);
                               
                     TV.draw_line(58+ValHorMov,horizon-24, 76+ValHorMov,horizon- 10,blanc);                
                             TV.draw_line(76+ValHorMov,horizon-10, 80+ValHorMov,horizon- 14,blanc); 
                               TV.draw_line(80+ValHorMov,horizon-14, 92+ValHorMov,horizon- 3,blanc); 
    
                   TV.draw_line(100+ValHorMov,horizon-3, 102+ValHorMov,horizon- 5,blanc); 
                   TV.draw_line(102+ValHorMov,horizon-5, 104+ValHorMov,horizon- 3,blanc); 

      //                                  lignes du milieu vers le bas
      //..............................................................................................................

      //      lignes principales
      //.....................................

      //explication du calcul:
      //le calcul en perpective ici utilise un "carré" "x^2" "x*x"
      //cette equation mathematique est assez proche de l'équation d'une perspective!

      uint16_t p =  (  (  ct0 * ct0 ) >> 5 ) +   horizon;
      uint16_t pN = (   (  ( ct0-1) * (ct0-1)  ) >> 5 ) +   horizon;
      uint16_t q = (  (  ct1 * ct1 ) >> 5 ) +   horizon;
      uint16_t qN =(   (  ( ct1-1) * (ct1-1)  ) >> 5 ) +   horizon;
      uint16_t r = (  (  ct2 * ct2 ) >> 5 ) +   horizon;
      uint16_t rN =(   (  ( ct2-1) * (ct2-1)  ) >> 5 ) +   horizon;
      uint16_t s = (  (  ct3 * ct3 ) >> 5 ) +   horizon;
      uint16_t sN =(   (  ( ct3-1) * (ct3-1)  ) >> 5 ) +   horizon;
      uint16_t t = (  (  ct4 * ct4 ) >> 5 ) +   horizon;
      uint16_t tN =(   (  ( ct4-1) * (ct4-1)  ) >> 5 ) +   horizon;
      uint16_t u = (  (  ct5 * ct5 ) >> 5 ) +   horizon;
      uint16_t uN =(   (  ( ct5-1) * (ct5-1)  ) >> 5 ) +   horizon;
      uint16_t v = (  (  ct6 * ct6 ) >> 5 ) +   horizon;
      uint16_t vN =(   (  ( ct6-1) * (ct6-1)  ) >> 5 ) +   horizon;
      uint16_t w = (  (  ct7 * ct7 ) >> 5 ) +   horizon;
      uint16_t wN =(   (  ( ct7-1) * (ct7-1)  ) >> 5 ) +   horizon;

      TV.draw_line(x0,p,x1,p,blanc); 
      TV.draw_line(x0,pN,x1,pN,noir);

      TV.draw_line(x0,q,x1,q,blanc); 
      TV.draw_line(x0,qN,x1,qN,noir);

      TV.draw_line(x0,r,x1,r,blanc); 
      TV.draw_line(x0,rN,x1,rN,noir);

      TV.draw_line(x0,s,x1,s,blanc); 
      TV.draw_line(x0,sN,x1,sN,noir);

      TV.draw_line(x0,t,x1,t,blanc); 
      TV.draw_line(x0,tN,x1,tN,noir);

      TV.draw_line(x0,u,x1,u,blanc); 
      TV.draw_line(x0,uN,x1,uN,noir);

      //      lignes relais de 40 à 168 
      uint16_t a =  (  (  cr0 * cr0 ) >> 5 ) +   horizon;
      uint16_t aN = (   (  ( cr0-1) * (cr0-1)  ) >> 5 ) +   horizon;
      uint16_t b =  (  (  cr1 * cr1 ) >> 5 ) +   horizon;
      uint16_t bN = (   (  ( cr1-1) * (cr1-1)  ) >> 5 ) +   horizon;
      uint16_t c =  (  (  cr2 * cr2 ) >> 5 ) +   horizon;
      uint16_t cN = (   (  ( cr2-1) * (cr2-1)  ) >> 5 ) +   horizon;
      uint16_t d =  (  (  cr3 * cr3 ) >> 5 ) +   horizon;
      uint16_t dN = (   (  ( cr3-1) * (cr3-1)  ) >> 5 ) +   horizon;  
      uint16_t e =  (  (  cr4 * cr4 ) >> 5 ) +   horizon;
      uint16_t eN = (   (  ( cr4-1) * (cr4-1)  ) >> 5 ) +   horizon;  
      uint16_t f =  (  (  cr5 * cr5 ) >> 5 ) +   horizon;
      uint16_t fN = (   (  ( cr5-1) * (cr5-1)  ) >> 5 ) +   horizon;  

      TV.draw_line(x0,a,x1,a,blanc); 
      TV.draw_line(x0,aN,x1,aN,noir);

      TV.draw_line(x0,b,x1,b,blanc); 
      TV.draw_line(x0,bN,x1,bN,noir);

      TV.draw_line(x0,c,x1,c,blanc); 
      TV.draw_line(x0,cN,x1,cN,noir);

      TV.draw_line(x0,d,x1,d,blanc); 
      TV.draw_line(x0,dN,x1,dN,noir);

      TV.draw_line(x0,e,x1,e,blanc); 
      TV.draw_line(x0,eN,x1,eN,noir);

      //                   lecture ADC
      //Pour faire varier un peu l'affichage on implémente une lecture aDC
      lectureADC();

      //         assignation de la lecture aDC au defilement de lignes, valeur mini = 7, valeur max = 10

      int Value= (int)avgValue;

      if (Value <256)
      {
        ecart=10;
      }
      else if (( Value <512) && ( Value>=256) )
      {
        ecart=9;
      }
      else if ( (Value <768) && (Value >=512)  )
      {
        ecart=8;
      }
      else if (Value >=768)
      {
        ecart=7;
      }

    } 
    else {    // et si condition de trig Input Low n'est pas remplie:

      TV.clear_screen(); //imprime un écran noir pour simuler Gate IN

    }
  }

}
//accolade de samplepin
 }

// SPIKE 2026-12-20: perspective() removed: too simple (SPIKE), to be replaced


// SPIKE 2026-12-20: PointJP3marches() removed: too similar to PointJPQuadrachromic, SPIKE kept that one


//***************************************************************************************************************************


//                                                           POINT JPQuadrachromic
//.........................................................................................................................................
//******************************************************************************************************************************************

void PointJPQuadrachromic()

{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes= TV.vres();
  const uint8_t xMilieu = hRes >> 1 ;  
  const uint8_t yMilieu = vRes >> 2 ;  
  const uint8_t blanc = 1;
  uint8_t xB;

  lectureADC(); //Pour faire varier un peu l'affichage on implémente une lecture aDC

  uint8_t Value= ( (  (int)avgValue >> 4 )  );   //lie l'ADC et renvoie en valeur entre 0 et 128
  if (Value >= ( vRes - 5) )
  {
    Value = ( vRes - 5 );
  }
  if (Value <= 3)
  {
    Value = 3;
  } 

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
    // TV.clear_screen(); //imprime un cache noir 
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:


  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:


      //          pattern
      //............................


     //draw_rect(x0,y0,width,height,color)
     
     TV.draw_rect(0, Value +60 , 29 ,8 ,1);   //draw_rect(x0,y0,width,height,color)
      TV.draw_rect(0, Value +68, 29 ,8 ,0);   //draw_rect(x0,y0,width,height,color)
 
        TV.draw_rect(30, Value +61 , 29 ,8 ,0);   //draw_rect(x0,y0,width,height,color)
      TV.draw_rect(30, Value +68, 29 ,8 ,1);   //draw_rect(x0,y0,width,height,color)
      
           TV.draw_rect(60, Value +60 , 29 ,8 ,1);   //draw_rect(x0,y0,width,height,color)
      TV.draw_rect(60, Value +68, 29 ,8 ,0);   //draw_rect(x0,y0,width,height,color)
      
              TV.draw_rect(90, Value +61 , 29 ,8 ,0);   //draw_rect(x0,y0,width,height,color)
      TV.draw_rect(90, Value +68, 29 ,8 ,1);   //draw_rect(x0,y0,width,height,color)


          TV.shift(1,0); 
          


    } 
    else {    // et si condition de trig Input Low n'est pas remplie:

      TV.clear_screen(); //imprime un cache noir au dessus du Viper 

    }
  }

}

//accolade de samplepin
 }

//***************************************************************************************************************************


//                                                           Brett1
//.........................................................................................................................................
//******************************************************************************************************************************************

void Brett1()

{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes= TV.vres();
  const uint8_t xMilieu = hRes >> 1 ;  
  const uint8_t yMilieu = vRes >> 2 ;  
  const uint8_t blanc = 1;
  const uint8_t noir = 2;
  uint8_t xB;

  lectureADC(); //Pour faire varier un peu l'affichage on implémente une lecture aDC

  uint8_t Value= ( (  (int)avgValue >> 4 )  );   //lie l'ADC et renvoie en valeur entre 0 et 128
 /*
  if (Value >= ( vRes - 5) )
  {
    Value = ( vRes - 5 );
  }
  if (Value <= 3)
  {
    Value = 3;
  } 
*/


{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
    // TV.clear_screen(); //imprime un cache noir 
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:




  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

      //          pattern
      //............................

{
  //explication:
  //lit l'ADC Value et renvoie en valeur entre 0 et 128

  if (Value < 29 )    
  {
  TV.clear_screen(); //imprime un cache noir 
  // TV.invert(); //Invert the data on the screen. 
  }

  
  //******************************** ****************************** ******************************
  
   else if (Value < 30 ) // valeur moyenne, environ 0V selon calibration d'offset du module
  {
   TV.draw_circle(xMilieu,yMilieu +25 ,12,blanc,-1); //draw_circle(x,y,radius,color,fillcolor)
  } 
       else if (Value < 31 )
  {  
   TV.draw_circle(xMilieu,yMilieu +25, 22,blanc,-1); //draw_circle(x,y,radius,color,fillcolor)
  }  
       else if (Value < 32 )
  {  
   TV.draw_circle(xMilieu,yMilieu +25, 32,blanc,-1); //draw_circle(x,y,radius,color,fillcolor)
  } 
       else if (Value < 33 )
  {
   TV.draw_circle(xMilieu,yMilieu +25, 42,blanc,-1); //draw_circle(x,y,radius,color,fillcolor)
  }  
       else if (Value < 34 )
  { 
   TV.draw_rect(xMilieu-6, yMilieu+19, 12, 12, blanc, -1); //draw_rect(x0,y0,width,height,color,fillcolor)
  } 
          else if (Value < 35 )
  { 
   TV.draw_rect(xMilieu-11, yMilieu+14, 22, 22, blanc, -1); //draw_rect(x0,y0,width,height,color,fillcolor)
  } 
          else if (Value < 36 )
  {    
   TV.draw_rect(xMilieu-22, yMilieu+3, 44, 44, blanc, -1); //draw_rect(x0,y0,width,height,color,fillcolor)
  }  
          else if (Value < 37 )
  {
   TV.draw_rect(xMilieu-32, yMilieu-7, 64, 64, blanc, -1); //draw_rect(x0,y0,width,height,color,fillcolor)
  } 
          else if (Value < 38 )
  {
   TV.draw_rect(xMilieu-42, yMilieu-17, 84, 84, blanc, -1); //draw_rect(x0,y0,width,height,color,fillcolor)
  }   
  
            else if (Value < 40 )
  { 
   TV.draw_rect(xMilieu-42, yMilieu+19, 84, 12, blanc, 1); //Croix part 1
  }   
            else if (Value < 41 )
  {
    
   TV.draw_rect(xMilieu-6, yMilieu-17, 12, 84, blanc, 1); //Croix part 2
  }     
  
            else if (Value < 42 )
  {
    TV.draw_rect(xMilieu+1, yMilieu+2, 22, 22, blanc, 1); // carré damier
    TV.draw_rect(xMilieu-22, yMilieu+25, 22, 22, blanc, 1); // carré damier
  } 
  
             else if (Value < 43 )
  {
    TV.draw_rect(xMilieu-22, yMilieu+2, 22, 22, blanc, 1); // carré damier
    TV.draw_rect(xMilieu+1, yMilieu+25, 22, 22, blanc, 1); // carré damier
  }  
  
            else if (Value < 44 )
  {
   TV.draw_rect(xMilieu-6, yMilieu+19, 12, 12, blanc, 1); //Un petit carré rempli blanc
  }  

           else if (Value < 45 )
  {
   TV.draw_rect(xMilieu-54, yMilieu-12, 12, 2, blanc, 1); //Une ligne horizontale de rectangle éspacés pour former des croix -Ligne1
     TV.draw_rect(xMilieu-30, yMilieu-12, 12, 2, blanc, 1); 
       TV.draw_rect(xMilieu-6, yMilieu-12, 12, 2, blanc, 1); 
         TV.draw_rect(xMilieu+18, yMilieu-12, 12, 2, blanc, 1); 
           TV.draw_rect(xMilieu+42, yMilieu-12, 12, 2, blanc, 1);  
  }  

           else if (Value < 46 )
  {
    
   TV.draw_rect(xMilieu-54, yMilieu+12, 12, 2, blanc, 1); //Une ligne horizontale de rectangle éspacés pour former des croix -Ligne2
     TV.draw_rect(xMilieu-30, yMilieu+12, 12, 2, blanc, 1); 
       TV.draw_rect(xMilieu-6, yMilieu+12, 12, 2, blanc, 1); 
         TV.draw_rect(xMilieu+18, yMilieu+12, 12, 2, blanc, 1); 
           TV.draw_rect(xMilieu+42, yMilieu+12, 12, 2, blanc, 1);  
  }  
  
           else if (Value < 47 )
  {
    
   TV.draw_rect(xMilieu-54, yMilieu+36, 12, 2, blanc, 1); //Une ligne horizontale de rectangle éspacés pour former des croix -Ligne3
     TV.draw_rect(xMilieu-30, yMilieu+36, 12, 2, blanc, 1); 
       TV.draw_rect(xMilieu-6, yMilieu+36, 12, 2, blanc, 1); 
         TV.draw_rect(xMilieu+18, yMilieu+36, 12, 2, blanc, 1); 
           TV.draw_rect(xMilieu+42, yMilieu+36, 12, 2, blanc, 1);  
  }  

           else if (Value < 48 )
  {
    
   TV.draw_rect(xMilieu-54, yMilieu+60, 12, 2, blanc, 1); //Une ligne horizontale de rectangle éspacés pour former des croix -Ligne4
     TV.draw_rect(xMilieu-30, yMilieu+60, 12, 2, blanc, 1); 
       TV.draw_rect(xMilieu-6, yMilieu+60, 12, 2, blanc, 1); 
         TV.draw_rect(xMilieu+18, yMilieu+60, 12, 2, blanc, 1); 
           TV.draw_rect(xMilieu+42, yMilieu+60, 12, 2, blanc, 1);  
  } 
           else if (Value < 50 )
  {
    
   TV.draw_rect(xMilieu-49, yMilieu-17, 2, 12, blanc, 1); //Une ligne verticale de rectangle éspacés pour former des croix Ligne1
    TV.draw_rect(xMilieu-25, yMilieu-17, 2, 12, blanc, 1);
      TV.draw_rect(xMilieu-1, yMilieu-17, 2, 12, blanc, 1);
         TV.draw_rect(xMilieu+23, yMilieu-17, 2, 12, blanc, 1);    
           TV.draw_rect(xMilieu+47, yMilieu-17, 2, 12, blanc, 1);  
  }
           else if (Value < 51 )
  {
   TV.draw_rect(xMilieu-49, yMilieu+7, 2, 12, blanc, 1); //Une ligne verticale de rectangle éspacés pour former des croix Ligne2
    TV.draw_rect(xMilieu-25, yMilieu+7, 2, 12, blanc, 1);
      TV.draw_rect(xMilieu-1, yMilieu+7, 2, 12, blanc, 1);
         TV.draw_rect(xMilieu+23, yMilieu+7, 2, 12, blanc, 1);    
           TV.draw_rect(xMilieu+47, yMilieu+7, 2, 12, blanc, 1);  
  }
           else if (Value < 52 )
  {
   TV.draw_rect(xMilieu-49, yMilieu+31, 2, 12, blanc, 1); //Une ligne verticale de rectangle éspacés pour former des croix Ligne2
    TV.draw_rect(xMilieu-25, yMilieu+31, 2, 12, blanc, 1);
      TV.draw_rect(xMilieu-1, yMilieu+31, 2, 12, blanc, 1);
         TV.draw_rect(xMilieu+23, yMilieu+31, 2, 12, blanc, 1);    
           TV.draw_rect(xMilieu+47, yMilieu+31, 2, 12, blanc, 1);  
  }
           else if (Value < 53 )
  {
    
   TV.draw_rect(xMilieu-49, yMilieu+55, 2, 12, blanc, 1); //Une ligne verticale de rectangle éspacés pour former des croix Ligne2
    TV.draw_rect(xMilieu-25, yMilieu+55, 2, 12, blanc, 1);
      TV.draw_rect(xMilieu-1, yMilieu+55, 2, 12, blanc, 1);
         TV.draw_rect(xMilieu+23, yMilieu+55, 2, 12, blanc, 1);    
           TV.draw_rect(xMilieu+47, yMilieu+55, 2, 12, blanc, 1);  
  }

 // draw_line(x0,y0,x1,y1,color)
  
           else if (Value < 54 )
  {
    TV.draw_line(xMilieu,yMilieu-19,xMilieu-49,yMilieu+66,1); //Une ligne pour figurer une tangeante du triangle coté G
     TV.draw_line(xMilieu,yMilieu-19,xMilieu+49,yMilieu+66,1); //Une ligne pour figurer une tangeante du triangle coté Dt
      TV.draw_line(xMilieu-49,yMilieu+66,xMilieu+49,yMilieu+66,1); //Une ligne pour figurer une tangeante du triangle en bas
  }
            else if (Value < 55 )
  {
    TV.draw_line(xMilieu,yMilieu-5,xMilieu-34,yMilieu+54,1); //Une ligne pour figurer une tangeante du triangle coté G
     TV.draw_line(xMilieu,yMilieu-5,xMilieu+34,yMilieu+54,1); //Une ligne pour figurer une tangeante du triangle coté Dt
      TV.draw_line(xMilieu-34,yMilieu+54,xMilieu+34,yMilieu+54,1); //Une ligne pour figurer une tangeante du triangle en bas
  } 
  
              else if (Value < 56 )
  {
    TV.draw_line(xMilieu,yMilieu+9,xMilieu-20,yMilieu+44,1); //Une ligne pour figurer une tangeante du triangle coté G
     TV.draw_line(xMilieu,yMilieu+9,xMilieu+20,yMilieu+44,1); //Une ligne pour figurer une tangeante du triangle coté Dt
      TV.draw_line(xMilieu-20,yMilieu+44,xMilieu+20,yMilieu+44,1); //Une ligne pour figurer une tangeante du triangle en bas
  } 

            else if (Value < 57 )
  {
  // TV.bitmap(16,38,LOGODUJAP);
  }  
  
            else if (Value < 58 )
  {
    
    TV.draw_circle(xMilieu,yMilieu +25, 42,blanc,1); //Un gros rond blanc
  }   


 /*           else if (Value < 58 )
  {
    
    TV.draw_rect(0, 0, 118, 96, blanc, 1); //Un gros carré blanc
  }  
*/

       else if (Value < 120 )
  {
      TV.invert(); //Invert the data on the screen. 
  } 
 
}
    } 

    else {    // et si condition de trig Input Low n'est pas remplie:

    TV.clear_screen(); //imprime un cache noir 
  
    }
  }

}
//accolade de samplepin
 }

//                                                           Gros Pixels
//.........................................................................................................................................
//******************************************************************************************************************************************

void GrosPixels()

{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes= TV.vres();
  const uint8_t xMilieu = hRes >> 1 ;  
  const uint8_t yMilieu = vRes >> 2 ;  
  const uint8_t blanc = 1;
  const uint8_t noir = 2;
  uint8_t xB;

  lectureADC(); //Pour faire varier un peu l'affichage on implémente une lecture aDC

  uint8_t Value= ( (  (int)avgValue >> 4 )  );   //lie l'ADC et renvoie en valeur entre 0 et 128
 /*
  if (Value >= ( vRes - 5) )
  {
    Value = ( vRes - 5 );
  }
  if (Value <= 3)
  {
    Value = 3;
  } 
*/


{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
    // TV.clear_screen(); //imprime un cache noir 
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:

  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

      //          pattern
      //............................

{
  //explication:
  //lit l'ADC Value et renvoie en valeur entre 0 et 128

  if (Value < 29 )    
  {
  TV.clear_screen(); //imprime un cache noir 
  // TV.invert(); //Invert the data on the screen. 
  }

  
  //******************************** ****************************** ******************************
  
     else if (Value < 30 ) // valeur moyenne, environ 0V selon calibration d'offset du module
  {
    TV.draw_rect(xMilieu-60, yMilieu-14, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
    
  } 
       else if (Value < 31 )
  {  
    TV.draw_rect(xMilieu-40, yMilieu-14, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
  }  
       else if (Value < 32 )
  {  
    TV.draw_rect(xMilieu-20, yMilieu-14, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
  } 
       else if (Value < 33 )
  {
    TV.draw_rect(xMilieu, yMilieu-14, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
  }  
       else if (Value < 34 )
  { 
    TV.draw_rect(xMilieu +20, yMilieu-14, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
  } 
          else if (Value < 35 )
  { 
    TV.draw_rect(xMilieu +40, yMilieu-14, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
  } 

          else if (Value < 36 )
  {
    TV.draw_rect(xMilieu-60, yMilieu+6, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite Nouvelle Ligne
  } 
          else if (Value < 37 )
  {
    TV.draw_rect(xMilieu-40, yMilieu+6, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
  }   
  
            else if (Value < 38 )
  { 
    TV.draw_rect(xMilieu-20, yMilieu+6, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
  }   
            else if (Value < 39 )
  { 
    TV.draw_rect(xMilieu, yMilieu+6, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
  }     
  
            else if (Value < 40 )
  {
    TV.draw_rect(xMilieu+20, yMilieu+6, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
  } 
  
             else if (Value < 41 )
  {
    TV.draw_rect(xMilieu+40, yMilieu+6, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
  }  


           else if (Value < 42 )
  {
    TV.draw_rect(xMilieu-60, yMilieu+26, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite Nouvelle Ligne
  }  

           else if (Value < 43 )
  {
    TV.draw_rect(xMilieu-40, yMilieu+26, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite   
 
  }  
  
           else if (Value < 44 )
  {
     TV.draw_rect(xMilieu-20, yMilieu+26, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite      
  
  }  

           else if (Value < 45 )
  {
     TV.draw_rect(xMilieu, yMilieu+26, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite        

  } 
           else if (Value < 46 )
  {
     TV.draw_rect(xMilieu+20, yMilieu+26, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite        

  }
           else if (Value < 47 )
  {
      TV.draw_rect(xMilieu+40, yMilieu+26, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite      
  }
           else if (Value < 48 )

  {
     TV.draw_rect(xMilieu-60, yMilieu+46, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite Nouvelle Ligne   

  }

           else if (Value < 49 )
  {
     TV.draw_rect(xMilieu-40, yMilieu+46, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite
  }
            else if (Value < 50 )
  {
     TV.draw_rect(xMilieu-20, yMilieu+46, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite
  } 
  
              else if (Value < 51 )
  {
      TV.draw_rect(xMilieu, yMilieu+46, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite 
    
  } 

            else if (Value < 52 )
  {
     TV.draw_rect(xMilieu+20, yMilieu+46, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite
  }  
  
            else if (Value < 53 )
  {
     TV.draw_rect(xMilieu+40, yMilieu+46, 18, 18, blanc, 1); //Un carré Blanc, de gauche à droite   

  }   


       else if (Value < 120 )
  {
      TV.invert(); //Invert the data on the screen. 
  } 
 
}
    } 

    else {    // et si condition de trig Input Low n'est pas remplie:

    TV.clear_screen(); //imprime un cache noir 
  
    }
  }

}
//accolade de samplepin
 }
 
 
 
//***************************************************************************************************************************

//                                                           VIPER MARK II
//.........................................................................................................................................
//******************************************************************************************************************************************

void vipersMarkII()

{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes= TV.vres();
  const uint8_t xMilieu = hRes >> 1 ;  
  const uint8_t yMilieu = vRes >> 2 ;  
  const uint8_t blanc = 1;

  uint8_t y;
  uint8_t yB;


  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();



  //                 assignation de la lecture aDC 
  //..................................................................................
  //lie l'ADC et renvoie en valeur entre 0 et 128
  uint8_t Value= ( (  (int)avgValue >> 4 )  );
  if (Value >= ( vRes - 5) )
  {
    Value = ( vRes - 5 );
  }
  if (Value <= 3)
  {
    Value = 3;
  } 

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
    // TV.clear_screen(); //imprime un cache noir 
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:


  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

//++++++++++++++++++++


  //          pattern
  //............................
  //set_pixel(x,y,color)
  y= random ( vRes) ;
  TV.set_pixel (120, y, blanc);
  TV.set_pixel (120-1, y, blanc);

  yB= random (vRes) ;                        //Imprime des ray de vitesse lumière
  TV.draw_line(0,yB,116-y,yB,blanc); 

  TV.bitmap(xMilieu+5,Value+10,VIPER); //imprime un Vaisseau Viper
  TV.bitmap(xMilieu+4,Value+6,VIPERBLACK); //imprime un cache noir au dessus du Viper 
  TV.bitmap(xMilieu+6,Value+23,VIPERBLACK); //imprime un cache noir en dessous du Viper 

  //mouvement de l'écran
  //shift(distance,direction)   direction =>  0=up 1 = down 2 = left 3=right 
  TV.shift(2,2) ; 

//+++++++++++++++++++++

    } 
    else {    // et si condition de trig Input Low n'est pas remplie:

      TV.clear_screen(); //imprime un cache noir au dessus du Viper 

    }
  }

}

//accolade de samplepin
 }
 
//************************************************************************************************************************************************************************************************
//**                    SPIKE 2026-12-21: RULE AUTOMATON (slot 10; mock-ups/library.html, card S)
//**
//**  A one-row cellular automaton: each new bottom row is worked out from the row above it with a simple rule (the
//**  3 cells above: left, middle, right -> on or off), and the picture scrolls up one row every 2 frames. The rows
//**  live only in the screen itself: no new RAM. The edges wrap round.
//**  CV = the rule (12 of them, over the 26..54 range: triangles, chaos, crystals...). Trig rising edge = reseed,
//**  taking turns: one dot in the middle, then a random row. With nothing at trig it reseeds by itself every ~5 s.
//**  FX held = inverted and paused.
//************************************************************************************************************************************************************************************************
const uint8_t ruleList[12] PROGMEM = {90, 30, 150, 110, 45, 73, 105, 18, 126, 57, 22, 60};

inline uint8_t rowBit(const uint8_t *r, uint8_t x) { return (r[x >> 3] >> (7 - (x & 7))) & 1; }

void ruleAutomaton()
{
  static boolean inverted = false;
  static uint8_t lastTrig = HIGH;
  static uint16_t idle = 0;
  static uint8_t flags = 0;                       // bit 0: next reseed is random; bit 1: frame toggle
  const uint8_t c = cvSpan(brettCV());            // 0..28

  if (digitalRead(samplePin) == LOW)              // FX: inverted, paused
  {
    if (!inverted) { TV.invert(); inverted = true; }
  }
  else
  {
    if (inverted) { TV.invert(); inverted = false; }
    uint8_t *scr = TV.screen;
    uint8_t *bottom = scr + 95 * 15;

    const uint8_t t = digitalRead(trigIn);
    boolean reseed = (t == HIGH && lastTrig == LOW);
    lastTrig = t;
    if (reseed) idle = 0;
    else if (++idle >= 360) { idle = 60; reseed = true; }   // no trig for 1 s: every 300 frames by itself

    if (reseed)                                   // the seed goes on the bottom row; the next step grows from it
    {
      flags ^= 1;
      for (uint8_t b = 0; b < 15; b++) bottom[b] = (flags & 1) ? (uint8_t)random(256) : 0;
      if (!(flags & 1)) bottom[7] = 0x08;         // one dot at x = 60
    }

    flags ^= 2;
    if (flags & 2)                                // one new row every 2 frames
    {
      const uint8_t rule = pgm_read_byte(&ruleList[(uint16_t)c * 12 / 29]);
      memmove(scr, scr + 15, 95 * 15);            // everything up one row: the old bottom row is now row 94
      const uint8_t *above = scr + 94 * 15;
      for (uint8_t b = 0; b < 15; b++)
      {
        uint8_t out = 0;
        for (uint8_t i = 0; i < 8; i++)
        {
          const uint8_t x = (b << 3) + i;
          const uint8_t n = (rowBit(above, x ? x - 1 : 119) << 2) | (rowBit(above, x) << 1) | rowBit(above, (x < 119) ? x + 1 : 0);
          out = (out << 1) | ((rule >> n) & 1);
        }
        bottom[b] = out;
      }
    }
  }
  showPatternNumber();
  TV.delay_frame(1);
}


//                                                                 WARP
//.........................................................................................................................................
//******************************************************************************************************************************************
void warp()
{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes= TV.vres();
  const uint8_t xMilieu = hRes >> 1 ;
  const uint8_t yMilieu = vRes >> 1 ;
  const uint8_t blanc = 1;
  const uint8_t noir =0;
  uint8_t x;
  uint8_t y;
  uint8_t tempsDaffichage;
  static uint8_t premiereFois = 1;

  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();



  //                 assignation de la lecture aDC 
  //..................................................................................
  //lie l'ADC et renvoie en valeur entre 0 et 16
  uint8_t Value= ( (  (int)avgValue >> 6 )  );
  tempsDaffichage = Value;
  if (tempsDaffichage < 5)
  {
    tempsDaffichage = 2;
  }


//____________

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
    // TV.clear_screen(); //imprime un cache noir 
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:


  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

//++++++++++++++++++++
  //          pattern
  //............................
  x= random ( hRes) ;
  y= random ( vRes );

/*

  if (1 == premiereFois )
  {
    //draw_rect(x0,y0,width,height,color,fillcolor)
    //draw_circle(x,y,radius,color,fillcolor) 
    //ATTENTION a ne pas dépasser un radius de plus de 50
    TV.clear_screen();
    for (uint16_t i = 0 ; i<16317; i++)
    {
      x= random ( hRes) ;
      y= random ( vRes );
      TV.set_pixel (x, y, blanc);
    }
    TV.draw_rect(0,0,hRes,vRes,blanc,blanc);
    for (uint8_t i = 0 ; i<200; i++)
    {
      TV.draw_circle(xMilieu,yMilieu,i>>2,noir,noir);

    }
    
    
    //ré initialisation de la variable
    premiereFois = 0;
  }


*/



  if (compteurISRglobal<tempsDaffichage)
  {   
    TV.draw_line(xMilieu,yMilieu,x,y,2);
    
    

    //TV.draw_line(xMilieu,yMilieu,x,y,noir);

  }
  else
  {
    //desaffichage
    //draw_circle(x,y,radius,color,fillcolor)    ATTENTION a ne pas dépasser un radius de plus de 50

    // SPIKE 2026-12-20: radius kept <= 44 (was up to 52, off the screen: wrote into other memory, see ligneA)
    for (uint8_t i = 0 ; i<12; i++)
    {
     TV.draw_circle(xMilieu,yMilieu,i<<2,0,0);
    }
    TV.draw_rect(0, 0, 119, 3, 0, 0);
    TV.draw_rect(0, 92, 119, 3, 0, 0);
  }

  //reinitialisation de la variable
  //................................
  //quand on atteint deux fois le temps d'affichage on reinitialise
  if (compteurISRglobal >=  (tempsDaffichage<<1) )
  {
    compteurISRglobal = 0;
  }

//+++++++++++++++++++++

    } 
    else {    // et si condition de trig Input Low n'est pas remplie:

      TV.clear_screen(); //imprime un cache noir au dessus du Viper 

    }
  }

}

//accolade de samplepin
 }

//                                                                SNAKE 
//.........................................................................................................................................
//******************************************************************************************************************************************

void snake()
{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes= TV.vres();
  const uint8_t yMilieu = vRes >> 2 ;
  const uint8_t blanc = 1;
  const uint8_t noir =0;
  const uint8_t radius = 2;
  const uint8_t tempsDaffichage = 1;
  uint8_t x;
  const uint8_t y = 1;



  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();



  //                 assignation de la lecture aDC 
  //..................................................................................
  //lie l'ADC et renvoie en valeur entre 0 et 128
  uint8_t Value= ( (  (int)avgValue >> 3 )  );
  if (Value >= ( hRes -5) )
  {
    Value = ( hRes - 5 );
  }
  if (Value <= 3)
  {
    Value = 3;
  } 

//____________

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
    // TV.clear_screen(); //imprime un cache noir 
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:


  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

//++++++++++++++++++++

  //          pattern
  //............................

  //draw_circle(x,y,radius,color,fillcolor)
  TV.draw_circle(Value,yMilieu,radius,blanc,blanc);

  //set_pixel(x,y,color)
  x= random ( hRes) ;
  TV.set_pixel (x, y, blanc);
  TV.set_pixel (x, y+1, blanc);
  
  //mouvement de l'écran
  //shift(distance,direction)   direction =>  0=up 1 = down 2 = left 3=right 
  TV.shift(1,1) ; 

//+++++++++++++++++++++

    } 
    else {    // et si condition de trig Input Low n'est pas remplie:

      TV.clear_screen(); //imprime un cache noir au dessus du Viper 

    }
  }

}

//accolade de samplepin
 }
 

 

 //                                                           10 point algorythme
//.........................................................................................................................................
//******************************************************************************************************************************************

// SPIKE 2026-12-21: waits as long as TV.delay(ms) did (TVout counts time in frames, ~16.6 ms each), but with whole
// numbers: TV.delay goes through TV.millis(), which pulls ~900 bytes of floating-point maths into the build.
void frameDelay(uint16_t ms)
{
  const unsigned long end = display.frames + ((uint32_t)ms * 3 + 49) / 50;   // ms / 16.67, rounded up
  while (display.frames < end);
}

void tenPointAlgorythme()
{
    
  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
          static uint16_t i = 0;
      i++;
   // TV.invert(); //Invert the data on the screen. ;
     //TV.clear_screen(); //imprime un cache noir 
        frameDelay(i);   // SPIKE 2026-12-21: was TV.delay(i)
     
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern de Brett:


  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

//++++++++++++++++++++

  //          pattern
/*............................
 *  Based on C64's 10 PRINT CHR$(205.5+RND(1)); : GOTO 10
 *  See: https://10print.org
 *  Ported to TVout by Danny Walker, 2018
 *  http://danny.makesthings.work
 */

int gridSize = 8; // The size of the tiles. Feel free to play with this and see what happens! It's best to keep it to a common factor of 128 and 96, so 4, 8, 16 etc.

  //TV.clear_screen(); // Wipe the screen clean so we can draw a new set of tiles to it.
        TV.clear_screen(); //imprime un cache noir
  
  for(int y=0;y<TV.vres();y+=gridSize){ // Loop over the horizontal rows of the tile grid.
    for(int x=0;x<TV.hres();x+= gridSize){ // For each row, loop over each individual tile horizontally.
      
     
      int randomNum = random(0,1024); // Generate a random number from 0-1023
      
      if(randomNum > avgValue){
        // Draw a forward slash
        TV.draw_line(x, y+gridSize, x+gridSize, y,1);
     
      } else {
        // Draw a backward slash
        TV.draw_line(x,y,x+gridSize, y+gridSize,1);
      }
    }

  }

}
    else {    // et si condition de trig Input Low n'est pas remplie:

     // TV.clear_screen(); //imprime un cache noir
      static uint16_t iGate = 0;
      iGate++; // incremente le delay tant que l'impulsion de Gate est négative
      frameDelay(iGate);   // SPIKE 2026-12-21: was TV.delay(iGate)
    }
  }

}

//accolade de samplepin
 }


//                                                                CANYON
//.........................................................................................................................................
//******************************************************************************************************************************************
// V3 (2026-08-11) -- "MUR D'ONDE" : après le portage bruit-synthétique (V1, "chapeaux de
// sorcière") et la cascade décorrélée façon canyon (V2, correcte mais une sinusoïde dans ce
// système dessinait des taupinières, pas des montagnes), Benoit a proposé plus simple et plus
// dans l'esprit "Telewizor = oscilloscope" : 9 lignes horizontales qui suivent TOUTES le même
// CV en direct (pas de décorrélation, pas de calques distincts, pas de masquage -- puisque les
// tracés sont identiques, superposer/occulter n'a pas de sens). Juste des copies de la même
// onde à 9 hauteurs de base différentes, qui bougent ensemble comme un peigne/un store vénitien.
//
// Technique identique à Canyon pour le décalage (TV.screen manipulé directement, une seule
// passe par ligne d'écran pour ne jamais décaler une même ligne deux fois dans la même frame --
// voir l'historique de cette conversation si ce n'est pas clair), mais RAM quasi nulle ici :
// pas d'état par ligne à mémoriser puisque toutes lisent le même décalage en direct, calculé une
// fois par frame.
//
// Pas de clamp du Y calculé exprès : une ligne dont le Y sort de [0, vRes-1] ne correspondra
// simplement à aucune rangée réelle de l'écran ce tour-ci, donc elle disparaît proprement en
// haut/bas d'écran au lieu de s'aplatir contre le bord (ce que faisait le clamp de Canyon,
// et qui casse l'effet ici).

const uint8_t canyonLayerCount = 8; // nombre de lignes du mur (pas des "calques" au sens Canyon) -- la 9e (tout en bas) retirée, elle sortait trop souvent de l'écran et cassait le drapé
const uint8_t canyonBaseline[canyonLayerCount] PROGMEM = {5, 16, 27, 38, 49, 60, 71, 82}; // réparties sur toute la hauteur
const uint8_t canyonAmplitude = 9; // partagée par toutes les lignes -- un mur, pas des calques distincts

void canyon()
{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes = TV.vres();
  const uint8_t rowBytes = hRes >> 3; // 120/8 = 15 octets par ligne dans le buffer TVout (1bpp)
  static uint8_t canyonInitialized = 0;

  if (!canyonInitialized)
  {
    TV.clear_screen();
    canyonInitialized = 1;
  }

  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern:
  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

      //          pattern
      //............................

      // décalage commun à toutes les lignes, calculé une seule fois par frame -- aucun état
      // à tenir entre les frames, tout vient du CV en direct
      int16_t centered = (int16_t)avgValue - 512;                    // -512..511, centré comme un CV bipolaire
      int16_t offset   = ((int16_t)centered * (int16_t)canyonAmplitude) >> 9; // -amplitude..amplitude environ, /512 = >>9

      // une seule passe par LIGNE d'écran : décale d'1px vers la gauche et réinjecte le bit si
      // une des lignes du mur tombe exactement sur cette rangée (pas de clamp -- voir plus haut)
      for (uint8_t row = 0; row < vRes; row++)
      {
        uint8_t bit = 0;
        for (uint8_t layerIndex = 0; layerIndex < canyonLayerCount; layerIndex++)
        {
          int16_t y = (int16_t)pgm_read_byte(&canyonBaseline[layerIndex]) - offset;
          if (y == (int16_t)row) { bit = 1; break; }
        }

        uint16_t rowStart = (uint16_t)row * rowBytes;
        for (uint8_t i = 0; i < rowBytes - 1; i++)
        {
          TV.screen[rowStart + i] = (TV.screen[rowStart + i] << 1) | (TV.screen[rowStart + i + 1] >> 7);
        }
        TV.screen[rowStart + rowBytes - 1] = (TV.screen[rowStart + rowBytes - 1] << 1) | bit;
      }

    }
    else {    // et si condition de trig Input Low n'est pas remplie:

      TV.clear_screen(); //imprime un cache noir
    }
  }
}

//accolade de samplepin
 }


//                                                                MATRIX RAIN
//.........................................................................................................................................
//******************************************************************************************************************************************
// Portage de "AttractMatrixRain" (HDI_BCKP, écran OLED 128x64) : colonnes de glyphes qui
// tombent façon Matrix. L'algo d'origine est déjà quasi idéal pour ce Nano : aucune traînée
// stockée en mémoire -- vitesse, longueur de traîne, déphasage et motif de glyphe sont tous
// recalculés à la volée à partir de l'indice de colonne et d'un seul compteur de frame global.
// Juste 2 octets de RAM persistante (un uint16_t) pour tout le pattern.
//
// Le CV pilote la vitesse de chute : plus la tension est haute, plus le compteur de frame
// avance vite à chaque appel (au lieu de +1 fixe), donc la pluie tombe plus vite.
//
// "unsigned int" fait 32 bits sur le Pi5/HDI mais seulement 16 sur cet AVR -- utilisé ici en
// uint16_t explicite ; le "bruit" du motif de glyphe est juste différent, pas moins convaincant.
// TV.set_pixel()/TV.draw_line() font déjà leur propre vérification de bornes en interne (vus
// dans TVout.cpp), donc pas besoin de re-vérifier chaque pixel individuellement ici -- seul un
// test au niveau de la traîne entière (comme dans l'original) évite de calculer un glyphe
// complet pour rien quand il est totalement hors écran.

void matrixRain()
{
  //    variables locales
  //......................
  const uint8_t hRes = TV.hres();
  const uint8_t vRes = TV.vres();
  static uint16_t frameCounter = 0;
  static uint16_t speedAccum = 0; // accumulateur fractionnaire (virgule fixe 8.8) pour un "très lent" réel

  //                   lecture ADC
  //........................................................
  //Pour faire varier un peu l'affichage on implémente une lecture aDC
  lectureADC();

  //                 assignation de la lecture aDC : le CV pilote la vitesse de chute
  //..................................................................................
  // mapping direct (pas centré) au retour d'expérience de Benoit sur le vrai module : au repos
  // l'entrée lit haut (pas au milieu comme sur les autres patterns CV du fichier), et l'envie
  // était plutôt "0V = très très lent, 5V = rapide". Un simple "+1 par appel" minimum ne
  // permettait pas d'aller plus lentement que ça -- l'accumulateur fractionnaire si : à 0V le
  // compteur n'avance que d'un cran tous les ~64 appels au lieu d'à chaque fois.
  uint16_t speedQ8 = 1 + ((uint16_t)avgValue << 1); // 1..2047 -- plancher à 1 (un cran tous les ~256 appels à 0V) pour ne jamais figer complètement tout en restant très très lent
  speedAccum += speedQ8;
  uint8_t frameStep = (uint8_t)(speedAccum >> 8);
  speedAccum &= 0x00FF; // ne garde que la partie fractionnaire pour le prochain appel

{
if(digitalRead(samplePin) == LOW) // Utilise le bouton de samplePin de l'oscilloscope
    {
    TV.invert(); //Invert the data on the screen. ;
  }
    else     // et si condition de samplePin high n'est pas remplie on passe au pattern:
  {
    blackScreen = digitalRead(trigIn);

    if (blackScreen == HIGH) {   // Mettre le pattern la dedans:

      //          pattern
      //............................
      // (frameStep peut être 0 à un tour donné quand le CV est très bas -- rien n'a bougé,
      // on ne redessine pas pour rien : ça évite un scintillement gratuit sans aucun gain visuel)
      if (frameStep > 0) {

      TV.clear_screen();

      const uint8_t columnSpacing = 8;
      const uint8_t columnCount   = hRes / columnSpacing; // 120/8 = 15
      const uint8_t glyphHeight   = 5;
      const uint8_t glyphSpacing  = 3;
      const uint8_t cellHeight    = glyphHeight + glyphSpacing; // 8

      for (uint8_t column = 0; column < columnCount; column++)
      {
        uint8_t x = column * columnSpacing + 1;

        // paramètres pseudo-aléatoires mais déterministes : chaque colonne a sa propre
        // vitesse, sa propre longueur de traîne et son propre déphasage
        uint8_t  speed       = 1 + ((column * 7 + 3) % 3);
        uint8_t  trailLength = 3 + ((column * 5 + 1) % 6); // remis à 3-8 (Benoit : plus joli malgré un peu plus de scintillement)
        uint16_t phase       = (uint16_t)(column * 17 + column * (uint16_t)column * 3) % 80;

        uint16_t wrapRange = vRes + trailLength * cellHeight;
        int16_t headY = (int16_t)(((uint32_t)frameCounter * speed * 2 + phase) % wrapRange) - (int16_t)(trailLength * cellHeight);

        for (uint8_t trail = 0; trail < trailLength; trail++)
        {
          int16_t y = headY - (int16_t)(trail * cellHeight);

          if (y < -(int16_t)glyphHeight || y >= (int16_t)vRes) continue; // traîne entière hors écran

          uint16_t pattern = (uint16_t)(column * 37 + trail * 19 + frameCounter * 11);

          for (uint8_t pixelY = 0; pixelY < glyphHeight; pixelY++)
          {
            uint16_t row = (pattern >> ((pixelY * 3) % 11)) ^ (pattern << ((pixelY + 1) % 5));

            for (uint8_t pixelX = 0; pixelX < 5; pixelX++)
            {
              if (row & (1 << pixelX))
              {
                TV.set_pixel(x + pixelX, (uint8_t)(y + pixelY), 1); // borne vérifiée en interne par TVout
              }
            }
          }

          if (trail == 0) // la tête de la traîne, plus dense pour rester identifiable
          {
            TV.draw_line(x, (uint8_t)(y + 2), x + 4, (uint8_t)(y + 2), 1); // y0==y1 -> TVout dispatche vers draw_row, pas le chemin diagonal coûteux
            TV.set_pixel(x + 2, (uint8_t)y, 1);
            TV.set_pixel(x + 2, (uint8_t)(y + 4), 1);
          }
        }
      }

      frameCounter += frameStep;

      } // fin du "if (frameStep > 0)"

    }
    else {    // et si condition de trig Input Low n'est pas remplie:

      TV.clear_screen(); //imprime un cache noir
    }
  }
}

//accolade de samplepin
 }





//************************************************************************************************************************************************************************************************
//**
//**                         SPIKE 2026-12-20: THREE BRETT1 VARIATIONS (mock-ups/brett1_variations.html: B2, D, E)
//**
//**  All three: CV picks the shape (same 0..63 scale as Brett1, ~29-30 = 0 V, below 29 = black).
//**  They wait for the next video frame each time round (TV.delay_frame), so they move at ~60 frames a second.
//**  Only small locals (the stack is tiny) and every shape stays inside the 120x96 screen (TVout's circles
//**  don't check the edges).
//**
//************************************************************************************************************************************************************************************************

// the CV as Brett1 reads it: 0..63
uint8_t brettCV()
{
  lectureADC();
  return (uint8_t)(avgValue >> 4);
}

// Brett1's shapes as outlines only: no filled blocks, the white disc as a ring, no invert
void brettOutline(uint8_t v)
{
  const uint8_t X = 60, Y = 24; // Brett1's xMilieu / yMilieu: the shapes sit around (60, 49)
  if (v < 33)                         // 29..32: circles r12, r22, r32, r42
  {
    TV.draw_circle(X, Y + 25, 12 + 10 * (v - 29), 1, -1);
  }
  else if (v < 38)                    // 33..37: squares 12, 22, 44, 64, 84
  {
    static const uint8_t sizes[5] PROGMEM = {12, 22, 44, 64, 84};
    const uint8_t s = pgm_read_byte(&sizes[v - 33]);
    TV.draw_rect(X - (s >> 1), Y + 25 - (s >> 1), s, s, 1, -1);
  }
  else if (v < 40) TV.draw_rect(X - 42, Y + 19, 84, 12, 1, -1);   // cross bar
  else if (v < 41) TV.draw_rect(X - 6, Y - 17, 12, 84, 1, -1);    // cross post
  else if (v < 42) { TV.draw_rect(X + 1, Y + 2, 22, 22, 1, -1); TV.draw_rect(X - 22, Y + 25, 22, 22, 1, -1); } // checker A
  else if (v < 43) { TV.draw_rect(X - 22, Y + 2, 22, 22, 1, -1); TV.draw_rect(X + 1, Y + 25, 22, 22, 1, -1); } // checker B
  else if (v < 44) TV.draw_rect(X - 6, Y + 19, 12, 12, 1, -1);    // small block
  else if (v < 48)                    // 44..47: rows of dashes
  {
    const uint8_t y = Y - 12 + 24 * (v - 44);
    for (uint8_t x = 6; x < 120; x += 24) TV.draw_rect(x, y, 12, 2, 1, -1);
  }
  else if (v < 53)                    // 48..52: columns of dashes (48 and 49 are the same, like Brett1)
  {
    const uint8_t y = (v < 50) ? Y - 17 : Y - 17 + 24 * (v - 49);
    for (uint8_t x = 11; x < 120; x += 24) TV.draw_rect(x, y, 2, 12, 1, -1);
  }
  else if (v < 56)                    // 53..55: triangles, big to small
  {
    static const int8_t tri[3][3] PROGMEM = {{-19, 49, 66}, {-5, 34, 54}, {9, 20, 44}}; // apex y, half width, base y
    const int8_t a = pgm_read_byte(&tri[v - 53][0]), w = pgm_read_byte(&tri[v - 53][1]), b = pgm_read_byte(&tri[v - 53][2]);
    TV.draw_line(X, Y + a, X - w, Y + b, 1);
    TV.draw_line(X, Y + a, X + w, Y + b, 1);
    TV.draw_line(X - w, Y + b, X + w, Y + b, 1);
  }
  else if (v == 57) TV.draw_circle(X, Y + 25, 42, 1, -1);          // the big disc, as a ring
  // 56 and 58..63: nothing
}


// SPIKE 2026-12-21 (mock-ups/drift_directions.html, C "burst"): each quarter of the screen moves 1 px a frame out
// toward its own corner, so the echoes open up from the middle in all four directions. Works straight on TVout's
// screen buffer (15 bytes a row, 1 bit a pixel, left pixel = top bit); the split is at x = 60 (the middle of
// byte 7) and y = 48. Nothing is drawn, so nothing can land off the screen. No new RAM.
void burstShift()
{
  uint8_t *s = TV.screen;
  memmove(s, s + 15, 47 * 15);                 // rows 1..47 -> 0..46 (top half up)
  memset(s + 47 * 15, 0, 15);
  memmove(s + 49 * 15, s + 48 * 15, 47 * 15);  // rows 48..94 -> 49..95 (bottom half down)
  memset(s + 48 * 15, 0, 15);
  for (uint8_t y = 0; y < 96; y++)
  {
    uint8_t *r = s + y * 15;
    const uint8_t mid = r[7];                  // x 56..63: 56..59 go left, 60..63 go right
    for (uint8_t k = 0; k < 7; k++) r[k] = (r[k] << 1) | (r[k + 1] >> 7);     // left half one pixel left
    for (uint8_t k = 14; k > 7; k--) r[k] = (r[k] >> 1) | (r[k - 1] << 7);    // right half one pixel right
    r[7] = ((mid << 1) & 0xE0) | ((mid >> 1) & 0x07);                         // the gap at x 59 / 60 stays black
  }
}

//                                                     BRETT DRIFT (echoes)
//  SPIKE 2026-12-21: now bursts out four ways (burstShift above) instead of only rising.
//  The picture rises 1 pixel a frame. The shape is stamped on each rising edge at TRIG IN; with no pulses
//  coming in, it stamps every 6 frames by itself. FX held = invert (like Brett1). Trig doesn't black out here.
//.........................................................................................................................................
void brettDrift()
{
  static uint8_t lastTrig = HIGH;
  static uint8_t sinceEdge = 255;     // frames since the last trig edge (255 = none for a while)
  static uint8_t frame = 0;

  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW)
  {
    TV.invert();
  }
  else
  {
    burstShift();                     // each quarter 1 pixel out toward its corner (was: TV.shift(1, 0), all up)

    const uint8_t trig = digitalRead(trigIn);
    boolean stamp = false;
    if (trig == HIGH && lastTrig == LOW) { stamp = true; sinceEdge = 0; }
    else if (sinceEdge < 255) sinceEdge++;
    lastTrig = trig;

    frame++;
    if (sinceEdge > 60 && (frame % 6) == 0) stamp = true; // no pulses for ~1 s: keep its own rhythm

    if (v < 29) TV.clear_screen();
    else if (stamp) brettOutline(v);
  }
  showPatternNumber();   // drawn after this frame's clear, or the number never shows
  TV.delay_frame(1);
}


//                                                     BRETT KALEIDO
//  A small shape stamped at a bouncing point, mirrored into all four corners. CV picks the shape (6 kinds)
//  and its size. A light fade (black specks) keeps it from filling up white. FX = invert, trig low = black.
//.........................................................................................................................................
void brettKaleido()
{
  static uint8_t kx = 20, ky = 14;
  static int8_t kdx = 2, kdy = 1;

  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW) TV.invert();
  else if (digitalRead(trigIn) == LOW) TV.clear_screen();
  else if (v < 29) TV.clear_screen();
  else
  {
    // the point bounces in the top-left quarter, kept 12 px from the edges so the biggest shape (r 11) fits
    kx += kdx; ky += kdy;
    if (kx <= 12 || kx >= 56) kdx = -kdx;
    if (ky <= 12 || ky >= 44) kdy = -kdy;

    const uint8_t kind = (v - 29) % 6;
    const uint8_t r = 3 + ((v - 29) >> 2);           // 3..11

    for (uint8_t m = 0; m < 4; m++)
    {
      const uint8_t x = (m & 1) ? 119 - kx : kx;
      const uint8_t y = (m & 2) ? 95 - ky : ky;
      switch (kind)
      {
        case 0: TV.draw_circle(x, y, r, 1, -1); break;                       // rings
        case 1: TV.draw_rect(x - r, y - r, r << 1, r << 1, 1, -1); break;    // squares
        case 2: TV.draw_line(x - r, y, x + r, y, 1); TV.draw_line(x, y - r, x, y + r, 1); break; // plus signs
        case 3: TV.draw_line(x, y - r, x + r, y, 1); TV.draw_line(x + r, y, x, y + r, 1);        // diamonds
                TV.draw_line(x, y + r, x - r, y, 1); TV.draw_line(x - r, y, x, y - r, 1); break;
        case 4: TV.draw_rect(x - 1, y - 1, 2, 2, 1, 1); break;               // dots
        default: TV.draw_circle(x, y, r, 1, 1); break;                       // discs
      }
    }

    for (uint8_t k = 0; k < 30; k++) TV.set_pixel(random(120), random(96), 0); // the fade
  }
  showPatternNumber();   // drawn after this frame's clear, or the number never shows
  TV.delay_frame(1);
}


//                                                     BRETT GEO
//  Brett1's idea (CV picks a shape, the shapes pile up) with a new set: diamonds, target rings, starburst,
//  big X, chevrons, double frame, hexagon, dot grid; the top of the range inverts.
//  SPIKE 2026-12-21: bands (thick lines) and string art (the curve, lower left) removed; the 10 shapes now
//  share CV 29..54, and the invert still starts at 55.
//  FX = invert, trig low = black.
//.........................................................................................................................................
void geoDiamond(uint8_t r)
{
  const uint8_t cx = 60, cy = 48;
  TV.draw_line(cx, cy - r, cx + r, cy, 1); TV.draw_line(cx + r, cy, cx, cy + r, 1);
  TV.draw_line(cx, cy + r, cx - r, cy, 1); TV.draw_line(cx - r, cy, cx, cy - r, 1);
}

void brettGeo()
{
  const uint8_t cx = 60, cy = 48;
  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW) TV.invert();
  else if (digitalRead(trigIn) == LOW) TV.clear_screen();
  else if (v < 29) TV.clear_screen();
  else
  {
    const uint8_t i = (v < 55) ? (uint8_t)(((uint16_t)(v - 29) * 10) / 26) : 10;   // 29..54 -> 0..9, 55 up -> invert
    switch (i)
    {
      case 0: geoDiamond(12); break;
      case 1: geoDiamond(26); break;
      case 2: geoDiamond(44); break;
      case 3: for (uint8_t r = 8; r <= 38; r += 10) TV.draw_circle(cx, cy, r, 1, -1); break;      // target rings
      case 4:                                                                                       // starburst
      {
        static const int8_t ray[8][2] PROGMEM = {{46, 0}, {33, 33}, {0, 46}, {-33, 33}, {-46, 0}, {-33, -33}, {0, -46}, {33, -33}};
        for (uint8_t k = 0; k < 8; k++) TV.draw_line(cx, cy, cx + (int8_t)pgm_read_byte(&ray[k][0]), cy + (int8_t)pgm_read_byte(&ray[k][1]), 1);
        break;
      }
      case 5: TV.draw_line(0, 0, 119, 95, 1); TV.draw_line(119, 0, 0, 95, 1); break;              // big X
      case 6:                                                                                       // chevrons
        for (uint8_t y = 30; y <= 66; y += 18) { TV.draw_line(cx - 24, y + 12, cx, y, 1); TV.draw_line(cx, y, cx + 24, y + 12, 1); }
        break;
      case 7: TV.draw_rect(4, 4, 111, 87, 1, -1); TV.draw_rect(10, 10, 99, 75, 1, -1); break;      // double frame
      case 8:                                                                                       // hexagon
      {
        static const int8_t hex[7][2] PROGMEM = {{30, 0}, {15, 26}, {-15, 26}, {-30, 0}, {-15, -26}, {15, -26}, {30, 0}};
        for (uint8_t k = 0; k < 6; k++)
          TV.draw_line(cx + (int8_t)pgm_read_byte(&hex[k][0]), cy + (int8_t)pgm_read_byte(&hex[k][1]),
                       cx + (int8_t)pgm_read_byte(&hex[k + 1][0]), cy + (int8_t)pgm_read_byte(&hex[k + 1][1]), 1);
        break;
      }
      case 9: for (uint8_t x = 8; x < 120; x += 16) for (uint8_t y = 8; y < 96; y += 16) TV.draw_rect(x - 1, y - 1, 2, 2, 1, 1); break; // dot grid
      default: TV.invert(); break;                                                                  // top: invert
    }
  }
  showPatternNumber();   // drawn after this frame's clear, or the number never shows
  TV.delay_frame(1);
}


//************************************************************************************************************************************************************************************************
//**
//**                    SPIKE 2026-12-20: TWO VIPER VARIATIONS (mock-ups/viper_variations.html: C Hyperspace, E5L Landing)
//**
//**  Same house rules as the Brett variations: frame-locked (TV.delay_frame), small locals, nothing drawn off the
//**  screen (the sprites are drawn pixel by pixel with set_pixel, which checks the edges).
//**
//************************************************************************************************************************************************************************************************

// a small sprite drawn like TVout's bitmap (its 0s are black too), but pixel by pixel so it can't run off the
// screen. rows: one uint16_t a row in PROGMEM, the left pixel = bit 15.
void drawSprite(uint8_t x, uint8_t y, const uint16_t *rows, uint8_t w, uint8_t h)
{
  for (uint8_t j = 0; j < h; j++)
  {
    const uint16_t r = pgm_read_word(&rows[j]);
    for (uint8_t i = 0; i < w; i++) TV.set_pixel(x + i, y + j, (r & (0x8000 >> i)) ? 1 : 0);
  }
}

const uint16_t SAUCER12x6[6] PROGMEM = {   // ....####.... / ..########.. / ##..#..#..## / ############ / ..########.. / ...#....#...
  0x0F00, 0x3FC0, 0xC930, 0xFFF0, 0x3FC0, 0x1080   // every row mirrors; windows = option D (mock-ups/saucer_options.html)
};
const uint16_t LANDER9x9[9] PROGMEM = {    // ...###... / ..#####.. / .##.#.##. / .#######. / ..#####.. / ..#...#.. / .#.....#. / ##.....## / .........
  0x1C00, 0x3E00, 0x6B00, 0x7F00, 0x3E00, 0x2200, 0x4100, 0xC180, 0x0000
};


//                                                     HYPERSPACE
//  Stars rush out from the centre like a jump to light speed. CV = speed (0 V and below: a slow drift; up: full
//  warp, with longer streaks). Nothing is stored: each star's distance is worked out from one running counter.
//  A saucer hangs in the middle. FX = invert, trig low = black.
//.........................................................................................................................................
const int8_t starDir[28][2] PROGMEM = {    // 28 directions, golden-angle spread; x and y*0.8, scaled by 64
  {64, 0}, {-47, 35}, {5, -51}, {39, 41}, {-63, -9}, {54, -28}, {-16, 50}, {-30, -45}, {60, 17}, {-59, 20},
  {27, -47}, {20, 49}, {-56, -25}, {62, -12}, {-36, 42}, {-9, -51}, {50, 32}, {-64, 3}, {45, -37}, {-2, 51},
  {-42, -39}, {64, 6}, {-52, 30}, {13, -50}, {33, 44}, {-61, -14}, {57, -23}, {-23, 48}
};

void hyperspace()
{
  static uint16_t phase = 0;             // distance travelled, in 1/16 px, wraps at 70 px
  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW) TV.invert();
  else if (digitalRead(trigIn) == LOW) TV.clear_screen();
  else
  {
    phase += 6 + ((v * 21) >> 4);        // 0.4 .. 5.6 px a frame
    if (phase >= 1120) phase -= 1120;

    // wait for the gap between frames, THEN wipe and redraw, so the TV never shows a half-drawn screen
    // (drawing mid-frame made the saucer flicker)
    TV.delay_frame(1);
    TV.clear_screen();
    for (uint8_t i = 0; i < 28; i++)
    {
      const int16_t dx = (int8_t)pgm_read_byte(&starDir[i][0]);
      const int16_t dy = (int8_t)pgm_read_byte(&starDir[i][1]);
      const int16_t d = ((phase >> 4) + i * 37) % 70 + 2;     // this star's distance from the centre
      const int16_t len = (d * (16 + v)) / 160;               // streak length grows with distance and speed
      const int16_t x0 = 60 + ((dx * d) >> 6), y0 = 48 + ((dy * d) >> 6);
      const int16_t x1 = x0 + ((dx * len) >> 6), y1 = y0 + ((dy * len) >> 6);
      if (x0 >= 0 && x0 < 120 && y0 >= 0 && y0 < 96 && x1 >= 0 && x1 < 120 && y1 >= 0 && y1 < 96)
        TV.draw_line(x0, y0, x1, y1, 1);
    }
    drawSprite(54, 45, SAUCER12x6, 12, 6);
    showPatternNumber();
    return;                              // this frame's wait was done before drawing
  }
  showPatternNumber();
  TV.delay_frame(1);
}


//                                                     LANDING
//  The lander hangs halfway down the screen while the stars rise past it (new ones come in at the bottom), so it
//  looks like it's coming down. CV moves it left and right; a little retro flame flickers under it.
//  FX = invert, trig low = black.
//.........................................................................................................................................
// TEST 2026-12-20: top right shows  now  lowest  highest  CV value (0..63); lowest/highest restart every ~4 s
void cvMeter(uint8_t v)
{
  static uint8_t lo = 63, hi = 0, t = 0;
  if (++t == 0) { lo = v; hi = v; }          // restart every 256 frames
  if (v < lo) lo = v;
  if (v > hi) hi = v;
  TV.draw_rect(88, 0, 31, 6, 0, 0);
  drawDigit3x5(89,  v / 10);  drawDigit3x5(93,  v % 10);
  drawDigit3x5(100, lo / 10); drawDigit3x5(104, lo % 10);
  drawDigit3x5(111, hi / 10); drawDigit3x5(115, hi % 10);
}

void landing()
{
  static uint8_t frame = 0;
  const uint8_t v = brettCV();

  if (digitalRead(samplePin) == LOW) TV.invert();
  else if (digitalRead(trigIn) == LOW) TV.clear_screen();
  else
  {
    frame++;
    TV.shift(2, 0);                                              // everything up 2 px
    TV.set_pixel(random(120), 94 + (frame & 1), 1);              // a new star comes in at the bottom (was 2 a frame)
    if (random(100) < 6) { const uint8_t sx = random(120); TV.draw_line(sx, 89, sx, 95, 1); } // a streak: 6% of frames (was 15%)

    // SPIKE's sine LFO reads 26..54 (measured 2026-12-20): that range spans the whole width
    const uint8_t c = (v < 26) ? 0 : (v > 54) ? 28 : v - 26;    // 0 .. 28
    const uint8_t x = 4 + (uint8_t)(((uint16_t)c * 104) / 28);   // 4 .. 108
    const uint8_t y = 42;
    TV.draw_rect(x - 3, y - 2, 14, 13, 0, 0);                    // wipe round it (the old copy has moved up)
    drawSprite(x, y, LANDER9x9, 9, 9);
    const uint8_t f = frame % 3;                                 // retro flame flicker
    if (f)
    {
      TV.set_pixel(x + 3, y + 9, 1); TV.set_pixel(x + 5, y + 9, 1); TV.set_pixel(x + 4, y + 10, 1);
      if (f == 1) TV.set_pixel(x + 4, y + 11, 1);
    }
  }
  // cvMeter(v);  // TEST: CV readout (top right: now / lowest / highest)
  showPatternNumber();
  TV.delay_frame(1);
}


//************************************************************************************************************************************************************************************************
//**
//**                         SPIKE 2026-12-20: GAME OF LIFE (23) + BOUNCE (24)   (mock-ups/library.html cards E and G)
//**
//**  Both: CV 26..54 (SPIKE's LFO range) = the whole range. Trig (falling edge, like circuitTrace) = an event;
//**  with nothing in trig they run by themselves. FX = picture inverted while held.
//**
//************************************************************************************************************************************************************************************************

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
uint8_t scratch[68];   // 68: Swarm's 16 specks (64) + its leader (4)
uint8_t scratchOwner = 255;
boolean scratchFresh()
{
  if (scratchOwner == variable_couleur) return false;
  scratchOwner = variable_couleur;
  return true;
}

// shared by the new patterns (only one runs at a time):
// trigEvent: true on a rising edge at TRIG IN; with no trig for 1 s, true every `every` calls by itself
uint8_t evLast = HIGH;
uint16_t evIdle = 0;
boolean trigEvent(uint16_t every)
{
  const uint8_t t = digitalRead(trigIn);
  const boolean edge = (t == HIGH && evLast == LOW);
  evLast = t;
  if (edge) { evIdle = 0; return true; }
  if (++evIdle >= 60 + every) { evIdle = 60; return true; }
  return false;
}
// fxHold: FX held = the picture inverted and paused (returns true while held: the pattern then does nothing)
uint8_t fxInverted = 0;
boolean fxHold()
{
  if (digitalRead(samplePin) == LOW) { if (!fxInverted) { TV.invert(); fxInverted = 1; } return true; }
  if (fxInverted) { TV.invert(); fxInverted = 0; }
  return false;
}
// a 64-step sine, -127..127 (one full turn)
const int8_t sin64[64] PROGMEM = {
  0, 12, 25, 37, 49, 60, 71, 81, 90, 98, 106, 112, 117, 122, 125, 126, 127, 126, 125, 122, 117, 112, 106, 98, 90, 81, 71, 60, 49, 37, 25, 12,
  0, -12, -25, -37, -49, -60, -71, -81, -90, -98, -106, -112, -117, -122, -125, -126, -127, -126, -125, -122, -117, -112, -106, -98, -90, -81, -71, -60, -49, -37, -25, -12
};
inline int8_t sinT(uint8_t i) { return (int8_t)pgm_read_byte(&sin64[i & 63]); }

//                                                           Game of Life
//.........................................................................................................................................
//  Conway's Life on a 60x48 grid of 2x2 blocks, worked out IN the screen buffer (no second copy: there's no RAM
//  for one). Only 4 rows of 8 bytes are kept: the old row above, the old row itself, the row below and old row 0
//  (row 47 wraps to it). Reads the top-left pixel of each block, writes both pixel rows.
//  CV = speed (frozen .. ~12 generations a second, less if the Nano can't keep up). Trig = a burst of cells.
//  Reseeds itself when it dies out or stops changing. Whatever was on screen before becomes the first seed.
//******************************************************************************************************************************************

// SPIKE 2026-12-21: the 4 rows now live in the shared scratch block (they are rewritten every step anyway)
#define lifeP (scratch)
#define lifeC (scratch + 8)
#define lifeN (scratch + 16)
#define lifeF (scratch + 24)

void lifeReadRow(uint8_t cy, uint8_t* r)                     // cells of row cy -> 60 bits (bit i = cell i)
{
  const uint8_t* s = TV.screen + (uint16_t)cy * 30;
  for (uint8_t b = 0; b < 8; b++) r[b] = 0;
  for (uint8_t k = 0; k < 15; k++)
  {
    const uint8_t v = s[k];                                  // 4 cells: pixels 0, 2, 4, 6 of the byte
    const uint8_t n = ((v >> 7) & 1) | ((v >> 4) & 2) | ((v >> 1) & 4) | ((v << 2) & 8);
    r[k >> 1] |= (k & 1) ? (n << 4) : n;
  }
}

inline uint8_t lifeBit(const uint8_t* r, uint8_t i) { return (r[i >> 3] >> (i & 7)) & 1; }

void lifeSeed()                                              // a burst of ~60 cells round a random spot
{
  const uint8_t cx = rnd8() % 60, cy = rnd8() % 48;
  for (uint8_t k = 0; k < 60; k++)
  {
    const uint8_t x = (cx + 54 + (rnd8() % 12)) % 60, y = (cy + 42 + (rnd8() % 12)) % 48;
    TV.set_pixel(x * 2, y * 2, 1); TV.set_pixel(x * 2 + 1, y * 2, 1);
    TV.set_pixel(x * 2, y * 2 + 1, 1); TV.set_pixel(x * 2 + 1, y * 2 + 1, 1);
  }
}

uint16_t lifeStep()                                          // one generation; returns how many cells changed
{
  uint16_t pop = 0, changed = 0;
  lifeReadRow(0, lifeF);
  lifeReadRow(47, lifeP);
  memcpy(lifeC, lifeF, 8);
  for (uint8_t cy = 0; cy < 48; cy++)
  {
    if (cy < 47) lifeReadRow(cy + 1, lifeN); else memcpy(lifeN, lifeF, 8);
    uint8_t* out = TV.screen + (uint16_t)cy * 30;
    uint8_t cl = lifeBit(lifeP, 59) + lifeBit(lifeC, 59) + lifeBit(lifeN, 59);   // column sums, sliding
    uint8_t cc = lifeBit(lifeP, 0) + lifeBit(lifeC, 0) + lifeBit(lifeN, 0);
    uint8_t nib = 0;
    for (uint8_t i = 0; i < 60; i++)
    {
      const uint8_t j = (i == 59) ? 0 : i + 1;
      const uint8_t cn = lifeBit(lifeP, j) + lifeBit(lifeC, j) + lifeBit(lifeN, j);
      const uint8_t self = lifeBit(lifeC, i);
      const uint8_t cnt = cl + cc + cn - self;
      const uint8_t alive = (cnt == 3 || (cnt == 2 && self)) ? 1 : 0;
      pop += alive;
      if (alive != self) changed++;
      if (alive) nib |= 0xC0 >> ((i & 3) << 1);
      if ((i & 3) == 3) { out[i >> 2] = nib; out[(i >> 2) + 15] = nib; nib = 0; }
      cl = cc; cc = cn;
    }
    memcpy(lifeP, lifeC, 8);
    memcpy(lifeC, lifeN, 8);
  }
  if (pop < 30) { lifeSeed(); lifeSeed(); }
  return changed;
}

void gameOfLife()
{
  scratchFresh();   // claims the scratch block (nothing to set up)
  static uint16_t acc = 0, idle = 0;
  static uint8_t still = 0;
  static boolean lastTrig = HIGH, inverted = false;

  const uint8_t c = cvSpan(brettCV());

  if (digitalRead(samplePin) == LOW)                         // FX: show it inverted, paused
  {
    if (!inverted) { TV.invert(); inverted = true; }
  }
  else
  {
    if (inverted) { TV.invert(); inverted = false; }

    const boolean t = digitalRead(trigIn);
    if (t == LOW && lastTrig == HIGH) { lifeSeed(); idle = 0; }
    else if (idle < 600) idle++;
    else { idle = 120; lifeSeed(); }                         // nothing patched: a burst every ~8 s
    lastTrig = t;

    acc += c;
    if (acc >= 140)
    {
      acc = 0;
      if (lifeStep() < 6) { if (++still > 40) { lifeSeed(); lifeSeed(); still = 0; } }
      else still = 0;
    }
  }
  showPatternNumber();
  TV.delay_frame(1);
}

//                                                           Bounce
//.........................................................................................................................................
//  A shape whose 4 corners bounce off the screen edges, each at its own speed, with 5 echoes behind it.
//  No history is stored: a coordinate bouncing between two walls is a triangle wave of a straight-line
//  "unfolded" position u, so each echo is just u a little earlier (16 bytes of RAM in all).
//  CV = speed. Trig = the shape: four-sided, three-sided, or two crossing lines.
//******************************************************************************************************************************************

const uint16_t bounceVel[8] PROGMEM = { 180, 140, 300, 220, 250, 330, 390, 160 };   // x0 y0 x1 y1 ... in 1/256 px
const uint16_t bounceU0[8] PROGMEM = { 3000, 9000, 41000, 20000, 15000, 30000, 52000, 40000 };   // start positions
#define bounceU ((uint16_t*)scratch)   // SPIKE 2026-12-21: in the shared scratch block, reset on entry

uint8_t bouncePos(uint16_t u, uint8_t k)                     // triangle wave: 0..119 for x (k even), 0..95 for y
{
  const uint16_t L = (k & 1) ? 24320 : 30464;               // 95*256, 119*256
  return (uint8_t)(((u < L) ? u : (uint16_t)(2 * L - u)) >> 8);
}

void bounceDraw(const uint8_t* p, uint8_t shape)
{
  if (shape == 0)      { for (uint8_t i = 0; i < 4; i++) { const uint8_t j = (i + 1) & 3; TV.draw_line(p[i*2], p[i*2+1], p[j*2], p[j*2+1], 1); } }
  else if (shape == 1) { for (uint8_t i = 0; i < 3; i++) { const uint8_t j = (i == 2) ? 0 : i + 1; TV.draw_line(p[i*2], p[i*2+1], p[j*2], p[j*2+1], 1); } }
  else                 { TV.draw_line(p[0], p[1], p[4], p[5], 1); TV.draw_line(p[2], p[3], p[6], p[7], 1); }
}

void bounce()
{
  static uint8_t shape = 0;
  static uint16_t idle = 0;
  if (scratchFresh()) memcpy_P(scratch, bounceU0, 16);
  static boolean lastTrig = HIGH;

  const uint16_t F = 38 + cvSpan(brettCV()) * 12;            // speed: 0.15 .. 1.46 x each corner's own

  const boolean t = digitalRead(trigIn);
  if (t == LOW && lastTrig == HIGH) { shape = (shape + 1) % 3; idle = 0; }
  else if (idle < 520) idle++;
  else { idle = 120; shape = (shape + 1) % 3; }             // nothing patched: changes every ~7 s
  lastTrig = t;

  uint16_t step[8];
  for (uint8_t k = 0; k < 8; k++)
  {
    const uint16_t L2 = (k & 1) ? 48640 : 60928;
    step[k] = (uint16_t)(((uint32_t)pgm_read_word(&bounceVel[k]) * F) >> 8);
    bounceU[k] += step[k];
    if (bounceU[k] >= L2) bounceU[k] -= L2;
  }

  TV.delay_frame(1);                                         // wait for the gap, then clear + draw (no flicker)
  TV.clear_screen();
  uint8_t p[8];
  for (uint8_t e = 0; e < 6; e++)                            // e = 0 is the shape, 1..5 its echoes (6 frames apart)
  {
    for (uint8_t k = 0; k < 8; k++)
    {
      const uint16_t L2 = (k & 1) ? 48640 : 60928;
      const uint16_t d = step[k] * 6 * e;
      const uint16_t u = (bounceU[k] >= d) ? bounceU[k] - d : bounceU[k] + L2 - d;
      p[k] = bouncePos(u, k);
    }
    bounceDraw(p, shape);
  }
  if (digitalRead(samplePin) == LOW) TV.invert();
  showPatternNumber();
}


//************************************************************************************************************************************************************************************************
//**
//**                    SPIKE 2026-12-21: NEW PATTERNS FROM THE LIBRARY (mock-ups/library.html)
//**
//**  House rules: state in the shared scratch block (set up when scratchFresh() is true), trigEvent() for the trig,
//**  fxHold() for FX (inverted + paused), nothing drawn off the screen, tables in PROGMEM.
//**
//************************************************************************************************************************************************************************************************

//                                                     RASTER BARS (25, card N)
//  Four bars swing up and down, overlapping as they pass, shaded with dot patterns (1-bit "glow"). Each bar row is
//  one memset straight into the screen. CV = swing speed. Trig = the spacing between the bars (bunched / even /
//  spread). Changes by itself every ~7 s with nothing at trig.
//.........................................................................................................................................
const uint8_t rasterShade[11] PROGMEM = {1, 2, 2, 3, 3, 3, 3, 3, 2, 2, 1};   // a bar's rows: 1 sparse dots, 2 half, 3 solid

void rasterBars()
{
  uint16_t &t = *(uint16_t*)scratch;            // the swing phase, in 1/256 of a sine-table step
  uint8_t  &k = scratch[2];                     // spacing: 0..2
  if (scratchFresh()) { t = 0; k = 1; }
  if (fxHold()) { TV.delay_frame(1); return; }

  if (trigEvent(400)) k = (k + 1) % 3;
  t += 26 + (cvSpan(brettCV()) * 9 >> 1);       // 26..152: slow sway to fast swing
  const uint8_t gap = 4 << k;                    // 4, 8 or 16 steps between bars

  TV.delay_frame(1);
  TV.clear_screen();
  for (uint8_t i = 0; i < 4; i++)
  {
    const uint8_t top = (uint8_t)(42 + ((int16_t)sinT((t >> 8) + i * gap) * 40) / 127);   // 2..82, bar to 92
    for (uint8_t j = 0; j < 11; j++)
    {
      const uint8_t y = top + j, d = pgm_read_byte(&rasterShade[j]);
      const uint8_t b = (d == 3) ? 0xFF : (d == 2) ? ((y & 1) ? 0x55 : 0xAA) : ((y & 1) ? 0x22 : 0x88);
      memset(TV.screen + (uint16_t)y * 15, b, 15);
    }
  }
  showPatternNumber();
}


//                                                     FLAMES (26, card W)
//  A 1-bit fire: the bottom row burns at random; every row above takes the row below it, nudged at random a pixel
//  left or right (8 pixels at a time), with random holes punched in, so the flames flicker, drift and die out as
//  they rise. All done in the screen itself, a byte at a time. CV = how high they reach. Trig = a flare (the fire
//  leaps up for a moment); one every ~4 s by itself with nothing at trig.
//.........................................................................................................................................
void flames()
{
  uint8_t &flare = scratch[0];
  if (scratchFresh()) flare = 0;
  if (fxHold()) { TV.delay_frame(1); return; }

  if (trigEvent(240)) flare = 12;
  if (flare) flare--;
  // a pixel survives a row unless n random bytes all hit it: n = 3 -> keeps 87.5 %, 6 -> 98.4 % (higher flames)
  uint8_t n = 3 + cvSpan(brettCV()) / 8;        // 3..6
  if (flare && n < 7) n++;

  uint8_t *scr = TV.screen;
  for (uint8_t y = 0; y < 95; y++)
  {
    uint8_t *r = scr + (uint16_t)y * 15;
    const uint8_t *below = r + 15;
    uint8_t dirs = 0;
    for (uint8_t b = 0; b < 15; b++)
    {
      if ((b & 3) == 0) dirs = rnd8();            // 2 random bits a byte: left, right or straight up
      const uint8_t d = dirs & 3; dirs >>= 2;
      uint8_t v = below[b];
      if (d == 1)      v = (v << 1) | ((b < 14) ? (below[b + 1] >> 7) : 0);   // take from the right
      else if (d == 2) v = (v >> 1) | ((b > 0) ? (below[b - 1] << 7) : 0);    // take from the left
      uint8_t holes = rnd8();
      for (uint8_t k = 1; k < n; k++) holes &= rnd8();
      r[b] = v & ~holes;
    }
  }
  uint8_t *bottom = scr + 95 * 15;                // the fuel: 75 % of the bottom row lit, 94 % in a flare
  for (uint8_t b = 0; b < 15; b++) bottom[b] = flare ? (rnd8() | rnd8() | rnd8() | rnd8()) : (rnd8() | rnd8());
  showPatternNumber();
}


//                                                     LIGHTNING (27, card H)
//  A bolt cracks down from the top, thick, with thin forks splitting off, then burns out (black specks eat it).
//  No recursion (the stack is tiny): a fork is a short loop inside the main one, and forks don't fork again.
//  CV = how jagged and branchy. Trig = a strike; one every ~2 s by itself with nothing at trig.
//.........................................................................................................................................
uint8_t boltStep(uint8_t x, uint8_t jag)            // the next x: up to jag pixels left or right, kept within 1..118
{
  int16_t nx = (int16_t)x + (int16_t)(rnd8() % (2 * jag + 1)) - jag;
  return (uint8_t)((nx < 1) ? 1 : (nx > 118) ? 118 : nx);
}

void lightning()
{
  if (fxHold()) { TV.delay_frame(1); return; }

  for (uint8_t k = 0; k < 70; k++) TV.set_pixel(rnd8() % 120, rnd8() % 96, 0);   // the burn-out
  if (trigEvent(120))
  {
    const uint8_t c = cvSpan(brettCV());
    const uint8_t jag = 2 + c / 3;                   // 2..11 px
    const uint8_t br = 13 + c * 2;                   // fork chance: 13..69 in 256 (5 % .. 27 %)
    TV.clear_screen();
    uint8_t x = 20 + rnd8() % 80, y = 0;
    for (uint8_t k = 0; k < 40 && y < 95; k++)
    {
      const uint8_t nx = boltStep(x, jag);
      uint8_t ny = y + 3 + (rnd8() & 3);
      if (ny > 95) ny = 95;
      TV.draw_line(x, y, nx, ny, 1);
      TV.draw_line(x + 1, y, nx + 1, ny, 1);       // thick main bolt (x+1 <= 119)
      if (rnd8() < br)                              // a fork: 3..8 thin segments from here
      {
        uint8_t fx = nx, fy = ny;
        const uint8_t len = 3 + rnd8() % 6;
        for (uint8_t f = 0; f < len && fy < 95; f++)
        {
          const uint8_t fnx = boltStep(fx, jag);
          uint8_t fny = fy + 3 + (rnd8() & 3);
          if (fny > 95) fny = 95;
          TV.draw_line(fx, fy, fnx, fny, 1);
          fx = fnx; fy = fny;
        }
      }
      x = nx; y = ny;
    }
  }
  showPatternNumber();
  TV.delay_frame(1);
}


//                                                     SAND (28, card T)
//  Grains pour from a spout and pile up into dunes. Worked out in the screen itself, 8 pixels at a time, bottom row
//  first: a grain falls if the pixel below is empty, else slips down-left or down-right if that's empty (side picked
//  at random per byte). 3 passes a frame. When the pile reaches the top it drains away (the floor opens: the whole
//  picture slides down off the screen). CV = where the spout pours (left to right). Trig = drain now.
//.........................................................................................................................................
void sandPass()
{
  uint8_t *scr = TV.screen;
  for (int8_t y = 94; y >= 0; y--)
  {
    uint8_t *r = scr + (uint16_t)y * 15, *d = r + 15;
    uint8_t sides = 0;
    for (uint8_t b = 0; b < 15; b++, sides >>= 1)
    {
      if ((b & 7) == 0) sides = rnd8();                                   // a fresh random side for each byte
      uint8_t cur = r[b];
      if (!cur) continue;
      const uint8_t fall = cur & ~d[b];                                   // straight down
      d[b] |= fall; cur &= ~fall;
      for (uint8_t t = 0; t < 2 && cur; t++)                              // stuck: one diagonal, then the other
      {
        const uint8_t dl = (b > 0) ? d[b - 1] : 0xFF, dr = (b < 14) ? d[b + 1] : 0xFF;
        if ((sides ^ t) & 1)                                              // down-right: pixel x -> x+1 below
        {
          const uint8_t m = cur & ~((d[b] << 1) | (dr >> 7));
          d[b] |= m >> 1;
          if (b < 14) d[b + 1] |= m << 7;
          cur &= ~m;
        }
        else                                                              // down-left: pixel x -> x-1 below
        {
          const uint8_t m = cur & ~((d[b] >> 1) | (dl << 7));
          d[b] |= m << 1;
          if (b > 0) d[b - 1] |= m >> 7;
          cur &= ~m;
        }
      }
      r[b] = cur;
    }
  }
}

void sand()
{
  uint8_t &drain = scratch[0];
  if (scratchFresh()) { drain = 0; TV.clear_screen(); }
  if (fxHold()) { TV.delay_frame(1); return; }

  uint8_t *scr = TV.screen;
  if (trigEvent(60000)) drain = 100;                // (no drain by itself: only on trig or when full)
  if (drain)
  {
    drain--;
    memmove(scr + 15, scr, 95 * 15);                // everything down 1 row
    memset(scr, 0, 15);
  }
  else
  {
    const uint8_t sx = 4 + (uint16_t)cvSpan(brettCV()) * 111 / 28;   // 4..115
    for (uint8_t k = 0; k < 2; k++)                 // 2 new grains a frame at the spout
    {
      const uint8_t x = sx + rnd8() % 3 - 1;
      if (!TV.get_pixel(x, 0)) TV.set_pixel(x, 0, 1);
    }
    for (uint8_t p = 0; p < 3; p++) sandPass();
    const uint8_t *a = scr + 16 * 15;                // full: 3 grains stacked at rows 16..18 anywhere
    for (uint8_t b = 0; b < 15; b++) if (a[b] & a[b + 15] & a[b + 30]) { drain = 100; break; }
  }
  showPatternNumber();
  TV.delay_frame(1);
}


//                                                     ORBITS (29, card O)
//  A small sun with 2..5 moons on tilted orbits, the inner ones faster; each leaves a dotted trail that fades
//  (black specks). Every moon's orbit is sized so its 3x3 dot stays inside the screen.
//  CV = speed of time. Trig = one more moon (2..5, then back to 2); one more every ~10 s by itself.
//  Scratch: [0..9] each moon's phase (1/256 of a sine step), [10..19] its last x,y (255 = none), [20] how many moons.
//.........................................................................................................................................
const uint8_t orbitSpeed[5] PROGMEM = {48, 23, 14, 10, 7};      // 16 x the mock-up's 3 / (R/14)^1.5
const uint8_t orbitRX[5] PROGMEM = {16, 27, 37, 48, 58};        // x radius (R x 7/6): 60 +- 58 -> 2..118
const uint8_t orbitRY[5] PROGMEM = {8, 15, 24, 34, 46};         // y radius (R x 0.55..0.95, capped): 48 +- 46 -> 2..94

void orbits()
{
  uint16_t *ph = (uint16_t*)scratch;
  uint8_t *old = scratch + 10;
  uint8_t &n = scratch[20];
  boolean reset = scratchFresh();
  if (reset) n = 3;
  if (fxHold()) { TV.delay_frame(1); return; }

  if (trigEvent(600)) { n = (n >= 5) ? 2 : n + 1; reset = true; }
  if (reset)
  {
    TV.clear_screen();
    for (uint8_t i = 0; i < 5; i++) { ph[i] = (uint16_t)(i * 21) << 8; old[i * 2] = 255; }
  }
  const uint8_t base = 13 + cvSpan(brettCV()) * 15 / 4;          // 13..118

  for (uint8_t k = 0; k < 30; k++) TV.set_pixel(rnd8() % 120, rnd8() % 96, 0);   // the fade
  TV.draw_rect(55, 43, 10, 10, 0, 0);                            // the sun: a clean patch, then a disc
  TV.draw_circle(60, 48, 4, 1, 1);
  for (uint8_t i = 0; i < n; i++)
  {
    ph[i] += (uint16_t)base * pgm_read_byte(&orbitSpeed[i]) / 16;
    const uint8_t a = ph[i] >> 8;
    const uint8_t x = 60 + ((int16_t)sinT(a + 16) * pgm_read_byte(&orbitRX[i])) / 127;
    const uint8_t y = 48 + ((int16_t)sinT(a) * pgm_read_byte(&orbitRY[i])) / 127;
    if (old[i * 2] != 255)                                       // the old spot becomes one trail dot
    {
      TV.draw_rect(old[i * 2] - 1, old[i * 2 + 1] - 1, 2, 2, 0, 0);
      TV.set_pixel(old[i * 2], old[i * 2 + 1], 1);
    }
    TV.draw_rect(x - 1, y - 1, 2, 2, 1, 1);                      // the moon: 3x3
    old[i * 2] = x; old[i * 2 + 1] = y;
  }
  showPatternNumber();
  TV.delay_frame(1);
}


//                                                     SWARM (30, card J)
//  Sixteen specks chase an invisible leader that loops round the screen, swirling like starlings, each drawn as a
//  2x2 dot with a short streak from where it just was. Updated every other frame (like the mock-up's 30 a second).
//  CV = how fast the leader flies. Trig = scatter: the swarm bursts apart, then regroups (by itself every ~6 s).
//  Scratch: 16 x {x, y in half pixels; vx, vy in 1/16 px a step} = 64 bytes, then the leader's two phases.
//.........................................................................................................................................
void swarm()
{
  int8_t *b = (int8_t*)scratch;                                  // speck i: b[4i] x, b[4i+1] y (as uint8), b[4i+2] vx, b[4i+3] vy
  uint16_t &tx = *(uint16_t*)(scratch + 64), &ty = *(uint16_t*)(scratch + 66);
  static uint8_t odd = 0;
  if (scratchFresh())
  {
    for (uint8_t i = 0; i < 16; i++)
    {
      scratch[i * 4] = 4 + rnd8() % 228; scratch[i * 4 + 1] = 4 + rnd8() % 180; b[i * 4 + 2] = 0; b[i * 4 + 3] = 0;
    }
    tx = 0; ty = 0;
  }
  if (fxHold()) { TV.delay_frame(1); return; }
  odd ^= 1;
  if (odd) { TV.delay_frame(1); return; }                        // one step every other frame

  const boolean scatter = trigEvent(180);
  const uint8_t base = 26 + cvSpan(brettCV()) * 11 / 2;          // 26..180
  tx += (uint16_t)base * 13 / 10; ty += (uint16_t)base * 21 / 10;
  const int16_t lx = 120 + ((int16_t)sinT(tx >> 8) * 96) / 127;  // the leader, in half pixels: 24..216
  const int16_t ly = 96 + ((int16_t)sinT(ty >> 8) * 72) / 127;   //                               24..168

  TV.delay_frame(1);
  TV.clear_screen();
  for (uint8_t i = 0; i < 16; i++)
  {
    uint8_t &x = scratch[i * 4], &y = scratch[i * 4 + 1];
    int16_t vx = b[i * 4 + 2], vy = b[i * 4 + 3];
    const uint8_t k = 6 + (i * 7) % 11;                          // how hard it chases: 6..16 (/1024), its own
    vx += ((lx - x) * k) / 128 + (int8_t)(rnd8() % 7) - 3;
    vy += ((ly - y) * k) / 128 + (int8_t)(rnd8() % 7) - 3;
    if (scatter) { vx += (int8_t)(rnd8() % 193) - 96; vy += (int8_t)(rnd8() % 193) - 96; }
    vx = vx * 61 / 64; vy = vy * 61 / 64;                        // drag
    if (vx > 127) vx = 127; if (vx < -127) vx = -127;
    if (vy > 127) vy = 127; if (vy < -127) vy = -127;
    b[i * 4 + 2] = vx; b[i * 4 + 3] = vy;

    const uint8_t ox = x >> 1, oy = y >> 1;
    int16_t nx = x + ((vx + (int16_t)(rnd8() & 7)) >> 3);        // 1/16 px -> half px, randomly rounded
    int16_t ny = y + ((vy + (int16_t)(rnd8() & 7)) >> 3);
    if (nx < 2) nx = 2; if (nx > 236) nx = 236;                  // 1..118 px
    if (ny < 2) ny = 2; if (ny > 188) ny = 188;                  // 1..94 px
    x = nx; y = ny;
    TV.draw_line(ox, oy, x >> 1, y >> 1, 1);                     // the streak
    TV.draw_rect(x >> 1, y >> 1, 1, 1, 1, 1);                    // the speck: 2x2
  }
  showPatternNumber();
}
