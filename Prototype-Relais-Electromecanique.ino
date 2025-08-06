/*********************************************************************************************
PROJET DE TEST AUTOMATISÉ DE 4 RELAIS ÉLECTROMÉCANIQUES DPDT AVEC MUX + PONT DE WHEATSTONE
Ce code sert à extraire la tension différentielle au pont Wheatstone, la résistance de contact Rx, ; la puissance de contact et vérifier la continuité des relais. Certains éléments, concepts et structures de ce projet doivent donner certaines bases qui peuvent servir à coder un système qui permet la cueillette d'information automatisée des relais MEMS. Les résultats sont affichés à la console, écran LCD et peuvent être exportés sous forme de fichier CSV.
*********************************************************************************************/

// Multiplexeur, c'est comme une switch rotatif électronique contrôlé par 4 signaux //numériques. Vous définissez S0–S3 en "HIGH" ou en "LOW" pour faire tourner la //switch et //faire la sélection du canal ou chemin voulue.
#include <Wire.h> //Pour la communication I2C (LCD)
#include <LiquidCrystal_I2C.h> //Écran LCD I2C
#include <CD74HC4067.h>
#include <SPI.h>
#include <SD.h>
LiquidCrystal_I2C LCD(0X27, 16, 2); //Objet LCD à l’adresse 0x27 avec 2 lignes de 16 caractères
const int chipSelect = 10; // Broche de sélection pour la carte SD
const int broches_Relais[4] = {2, 3, 4, 5}; //Broches de contrôle des relais (via transistors)
int Test = 1; // # du cycle des tests

const int MuxCanaux_Relais[4] = {1, 3, 5, 7}; //Côté "sortie pont" Rx (N/O du relais)
const int MuxCanaux_Ref[4]    = {0, 2, 4, 6}; //Côté "référence pont" (COM du relais)
const int MuxSIG = A0; // Sortie commune du MUX vers entrée analogique Arduino
const int S0 = 6, S1 = 7, S2 = 8, S3 = 9; //Broches de sélection du MUX

const float Vin = 5.0; //Tension d’alimentation du pont
const float Resistance_Fixe = 12.1; // 12.1Ω fixe pont de Wheatstone (R1 = R2 = R3)

File dataFile; //Fichier de sortie SD

void setup() {
  Serial.begin(9600);

  //Initialisation des relais comme sorties sur l'Arduino et mise à l'état (OFF)
  for (int i = 0; i < 4; i++) {
    pinMode(broches_Relais[i], OUTPUT);
    digitalWrite(broches_Relais[i], LOW);
  }

  //Configuration des 4 broches de sélection du MUX pour choisir les chemins
  pinMode(S0, OUTPUT);
  pinMode(S1, OUTPUT);
  pinMode(S2, OUTPUT);
  pinMode(S3, OUTPUT);

  //Initialisation de la carte SD pour avoir les résultats en format .csv 
  if (!SD.begin(chipSelect)) {
    Serial.println("Erreur : carte SD non détectée !");
  } else {
 
//Vérifie si fichier existe. Fichier doit être moins que 7 caractère(Mesure vs Mesures, sinon ne lie pas)
    if (!SD.exists("Mesure.csv")) {
      dataFile = SD.open("Mesure.csv", FILE_WRITE);
      if (dataFile) {
//Écriture des en-têtes CSV une seule fois, seulement si le fichier n'existe pas encore
      dataFile.println("TEST,Relais,V_Rx(V),V_Ref(V),V_diff(V),Continuite,R_contact(ohms),P_contact(W)");
      dataFile.close();
      }
    }
  }
  Serial.println(">>>>>>>>> SYSTEME DE TEST DES RELAIS PRÊT <<<<<<<<<"); //Affichage console

//Initialisation de l'écran LCD
LCD.init();  //Démarre l'écran LCD (initialisation)
LCD.backlight(); //Allume l'éclairage arrière de l'écran
LCD.setCursor(0,0); //Positionne le curseur en haut à gauche (ligne 0, colonne 0)
LCD.print("Système pret");  //Message pour indiquer que système est prêt
LCD.setCursor(0,1); //Curseur à la 2ième ligne
LCD.print("Test#1");  //Afficher le 1er test
}
//Boucle principale
void loop() {
  dataFile = SD.open("Mesure.csv", FILE_WRITE); //Ouverture fichier CSV à chaque cycle de Test

  if (dataFile) {
    
    dataFile.print("TEST#");  // Colonne TEST dans fichier .csv
    dataFile.print(Test)
    dataFile.println(",");
  }
  Serial.print("                      TEST# ");  //Affichage console
  Serial.println(Test); //Va afficher le test en cours à la console
  
  // Ecran LCD
  LCD.clear();  //Efface l'écran LCD avant d'afficher de nouvelles infos
  LCD.setCursor(0,0); //Positionne curseur sur la 1ère ligne  
  LCD.print("Test# ");                            
  LCD.print(Test); //Affiche le # du test en cours sur le LCD                               

  for (int i = 0; i < 4; i++) {
    Serial.print(">>RELAIS "); //Affichage console relais 1, relais 2...etc
    Serial.println(i + 1);
    
    //Ecran LCD, affiche le numéro du relais testé sur la 2ième ligne
    LCD.setCursor(0,1);                                
    LCD.print("R");                            
    LCD.print(i+1);  //Affiche le # du test en cours sur le LCD                               
    LCD.print("=");

    digitalWrite(broches_Relais[i], HIGH); // Active le relais actuel
    delay(300);  //Temps d'attente 0.3 seconde pour la stabilisation mécanique

    select_Chemin_Mux(MuxCanaux_Relais[i]);
    int adc_Rx = analogRead(MuxSIG); //Lecture ADC côté Rx (Analog to Digital)

    select_Chemin_Mux(MuxCanaux_Ref[i]);
    int adc_Ref = analogRead(MuxSIG); // Lecture ADC côté Ref

    float tension_Rx = adc_Rx * (Vin / 1023.0); // Conversion en tension réelle
    float tension_Ref = adc_Ref * (Vin / 1023.0); //Conversion en tension réelle
    float V_diff = tension_Rx - tension_Ref; //Tension différentielle 
    float resistance_contact = (V_diff / (Vin - V_diff)) * Resistance_Fixe; //Rés. contact
    float puissance_contact = (V_diff * V_diff) / resistance_contact; //Puiss contact P=V^2/R

    //Affichage à la console
    Serial.print("  V_Rx: "); 
    Serial.print(tension_Rx, 3); 
    Serial.print(" V | ");
    Serial.print("V_Ref: "); 
    Serial.print(tension_Ref, 3); 
    Serial.print(" V | ");
    Serial.print("V_diff: "); 
    Serial.print(V_diff, 4); 
    Serial.println(" V");

    //Continuité si tension différentielle est moins que 200 mV et affichage à la console
    if (abs(V_diff) < 0.250) {
      Serial.println("√ CONTINUITÉ OK"); //Affiche que le relais est OK à la console
      
      //Ecran LCD, affiche la résistance de contact à la 4 ième colonne de la 2ième ligne
      LCD.setCursor(4,1);  
      LCD.print(resistance_contact,2);
      LCD.print("ohms");
      //Affiche que le relais est OK à l'écran LCD, 12 ième colonne, 2ième ligne
      LCD.setCursor(14,1); 
      LCD.print("OK");
    
    } else {
      //Affichage à la console et écran LCD si relais est défectueux
      Serial.println("**CONTACT OUVERT, RELAIS DÉFECTUEUX**");
      LCD.setCursor(4,1);                                
      LCD.print("DEFECTUEUX  ");
      delay(5000);
      LCD.clear();
    }

    //Console, affichage console pour résistance de contact du relais et puissance de contact
    Serial.print("  R_contact: "); 
    Serial.print(resistance_contact, 2); 
    Serial.println(" ohms");
    Serial.print("  P_contact: "); 
    Serial.print(puissance_contact, 2); 
    Serial.println(" W");

                             

    // Écriture CSV dans le fichier
    if (dataFile) {
      //Ecriture en CSV : TEST,Relais,V_Rx,V_Ref,V_diff,Continuite,R_contact,P_activation
      dataFile.print(",");
      dataFile.print(i + 1); // Numéro relais
      dataFile.print(","); // Séparation des colonnes avec , au lieu de ; pour colonnes Excel
      dataFile.print(tension_Rx, 3);
      dataFile.print(",");
      dataFile.print(tension_Ref, 3);
      dataFile.print(",");
      dataFile.print(V_diff, 4);
      dataFile.print(",");

      // Pour la continuité, on écrit "OK" ou "DEFECTUEUX"
      if (abs(V_diff) < 0.250) {
        dataFile.print("OK");
      } else {
        dataFile.print("DEFECTUEUX");
      }
      dataFile.print(",");
      dataFile.print(resistance_contact, 2);
      dataFile.print(",");
      dataFile.println(puissance_contact, 2);
    }

    delay(1000); //Délai entre chaque relais suivant

    Serial.println("------------------------"); //Ligne de séparation affichage à la console
    digitalWrite(broches_Relais[i], LOW); //Désactive le relais
    delay(1000); //Délais 1 sec
  }

  if (dataFile) {
    dataFile.println();  // Ligne vide 
    dataFile.close(); //Fermeture du fichier SD après chaque cycle
  }

  Serial.println(); // Ligne vide console
  Serial.println(); // Ligne vide console

  Test++;   //Incrémente le cycle de Test de 1
  delay(3000); //Pause avant le prochain Test complet
}

// Fonction d’aide pour sélectionner un canal du MUX
void select_Chemin_Mux(int canal) {
  digitalWrite(S0, bitRead(canal, 0));
  digitalWrite(S1, bitRead(canal, 1));
  digitalWrite(S2, bitRead(canal, 2));
  digitalWrite(S3, bitRead(canal, 3));
}
