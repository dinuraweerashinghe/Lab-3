#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>

volatile uint8_t emergency_flag = 0;
volatile uint8_t pedestrian_flag = 0;
volatile uint8_t maintenance_flag = 0;

void init_hardware(void);
void clear_all_leds(void);
void run_normal_mode(void);
void handle_emergency(void);
void handle_pedestrian(void);
void handle_maintenance(void);

int main(void) {
    init_hardware();
    sei();

    while (1) {
        if (emergency_flag) {
            handle_emergency();
        } else if (maintenance_flag) {
            handle_maintenance();
        } else if (pedestrian_flag) {
            handle_pedestrian();
        } else {
            run_normal_mode();
        }
    }
    return 0;
}

void init_hardware(void) {
    DDRB |= (1 << PB0) | (1 << PB1) | (1 << PB2) | (1 << PB3) | (1 << PB4);
    
    DDRD &= ~((1 << PD2) | (1 << PD3) | (1 << PD4));
    PORTD |= (1 << PD2) | (1 << PD3) | (1 << PD4);

    EICRA |= (1 << ISC01) | (1 << ISC11); 
    EICRA &= ~((1 << ISC00) | (1 << ISC10));
    EIMSK |= (1 << INT0) | (1 << INT1); 

    PCICR |= (1 << PCIE2);   
    PCMSK2 |= (1 << PCINT20);
}

void clear_all_leds(void) {
    PORTB &= ~((1 << PB0) | (1 << PB1) | (1 << PB2) | (1 << PB3) | (1 << PB4));
}

ISR(INT0_vect) {
    emergency_flag = 1;
}

ISR(INT1_vect) {
    if (!emergency_flag && !maintenance_flag) {
        pedestrian_flag = 1;
    }
}

ISR(PCINT2_vect) {
    if (!(PIND & (1 << PD4))) {
        maintenance_flag = !maintenance_flag;
    }
}

void run_normal_mode(void) {
    clear_all_leds();
    PORTB |= (1 << PB2) | (1 << PB3); 
    for(int i=0; i<500; i++) { 
        _delay_ms(10); 
        if (emergency_flag || pedestrian_flag || maintenance_flag) return; 
    }
    clear_all_leds();
    PORTB |= (1 << PB0) | (1 << PB4); 
    for(int i=0; i<500; i++) { 
        _delay_ms(10); 
        if (emergency_flag || pedestrian_flag || maintenance_flag) return; 
    }
}

void handle_emergency(void) {
    clear_all_leds();
    PORTB |= (1 << PB2) | (1 << PB3);
    _delay_ms(10000); 
    
    emergency_flag = 0; 
}

void handle_pedestrian(void) {
    PORTB |= (1 << PB1); 
    _delay_ms(5000);

    clear_all_leds();
    PORTB |= (1 << PB0) | (1 << PB4);
    _delay_ms(10000);

    pedestrian_flag = 0;
}

void handle_maintenance(void) {
    while (maintenance_flag) {
        clear_all_leds();
        PORTB |= (1 << PB1);
        _delay_ms(500);
        PORTB &= ~(1 << PB1);
        _delay_ms(500);

        if (emergency_flag) {
            break;
        }
    }
}