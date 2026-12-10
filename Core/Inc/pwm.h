#ifndef PWM__H
#define PWM__H

extern char pwm_ventilacao;
extern char pwm_cozimento;

void set_pwm_ventilacao(float duty_cycle);

void set_pwm_cozimento(float duty_cycle);

void init_pwm();

#endif
