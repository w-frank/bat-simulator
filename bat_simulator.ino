/**
 * BAT SIMULATOR for testing bat detectors.
 * Attempts to emulate "hockey-stick" sliding chirps and quick FM hunting clicks 
 * Square-wave generator adapted from:
 * https://forum.arduino.cc/index.php?PHPSESSID=r994n5acmnip4de52nf2qoc6c2;topic=116094.msg885608#msg885608 
 * Attach 40 kHz piezo transducer between GND & pin 9 in series with a
 * 100ohm resistor.
 */

#include <avr/io.h>
#include <avr/interrupt.h>


void setup() 
{
    pinMode(9, OUTPUT);
    //pinMode(10, OUTPUT);
    Serial.begin(115200);
    Serial.println("--Bat Simulator--"); 
    pinMode(LED_BUILTIN, OUTPUT);
}

void loop() 
{
    // a sequence of normal chirps
    int num_chirps = random(10, 20);
    Serial.println(String(num_chirps) + " chirps");
    for (int count = 0; count <= num_chirps; count++) 
    {
        batChirp(random(55000, 57000), random(40000, 42000));
        delay(random(70, 85));
    }
    // every now and then, do a sequence of "FM" hunting clicks after a sequence
    if (random(0, 3) == 0) 
    {
    
        float click_delay = random(70, 85);
        long click_high = 56000;
        long click_low = 42000;
        int num_clicks = random(10, 18);
        Serial.println(String(num_clicks) + " clicks");
        for (int count = 0; count <= num_clicks; count++)
        {
            batChirp(click_high, click_low);
            delay(click_delay);
            // shrink the delay time and frequencies each time 
            // (constrained to sane values)
            click_delay = constrain(click_delay * 0.75, 0.1, 85);
            click_high = constrain(click_high * 0.98, 40000, 65000);
            click_low = constrain(click_low * 0.98, 30000, 65000);
            //Serial.println("Click delay: " + String(click_delay) + " High: " \ 
            //    + String(clickHigh)+ " Low: " + String(clickLow));
        }
    }

    // pause between sequences
    delay(random(2000, 6000));
}

void batChirp(long start_freq, long end_freq) 
{
    int step_size = 400; // Hz per step of first loop (gets smaller during later loops)
    digitalWrite(LED_BUILTIN, HIGH);
    DFG_On();
    for (long freq = start_freq; freq >= end_freq;) 
    { 
        DFG_Freq(freq); // Play the frequency sweep
        step_size = (step_size * .994); // step_size shrinks with each loop to 
                                        // approximate a "hocky stick" log pitch envelope
        freq = freq - (step_size + 1);  // BUT it will never reach end_freq
                                        // (since it decreases by a fraction of itself) so we add 1 
        // Serial.println(freq); // debugging slows things down
    }
    DFG_Off();
    digitalWrite(LED_BUILTIN, LOW);
}

// "DFG" is a dynamic function generator (precise square wave using timers)
void DFG_On() 
{
    cli(); // disable interrupts
    // Registers for timer 1
    TCCR1A = 0; // clear TCCR1A register
    TCCR1B = 0; // clear TCCR1B register
    TCNT1 = 0;  // initialise timer counter
    TCCR1A |= _BV(COM1A0); // + _BV(COM1B0); // set OC1A/OC1B on compare match
    TCCR1B |= _BV(WGM12); // set Clear Timer on Compare Match (CTC) mode
    TCCR1C = _BV(FOC1A); // force an immediate compare match on the waveform generation unit
}

void DFG_Off() 
{
    TCCR1A &= ~(1 << COM1A0); // clear OC1A on compare match 
    sei(); // enable interupts
}

void DFG_Freq(unsigned long temp_freq)
{
    temp_freq = temp_freq * 2; // timer toggles a pin on every match,
                               // one full cycle requires two toggle events
    if (temp_freq > 122 && temp_freq < 1000001) 
    {
        // High frequency - use 8 MHz clock
        OCR1A = (8000000/temp_freq)-1;
        TCCR1B |= _BV(CS10); // no timer prescaling
    }
    else if (temp_freq <= 122 && temp_freq > 15) 
    {
        // Medium frequency - use 1 MHz clock
        OCR1A = (1000000/temp_freq)-1; 
        TCCR1B |= _BV(CS11); // Prescaler set to 8
    }
    else if (temp_freq <= 15 && temp_freq > 4)
    {
        // Low frequency - use 125 kHz clock
        OCR1A = (125000/temp_freq)-1;
        TCCR1B |= _BV(CS10) + _BV(CS11); // Prescaler set to 64
    }
}
