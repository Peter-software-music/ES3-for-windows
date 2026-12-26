# Parâmetros

> Arquivo gerado por `es3_parameter_doc` a partir de `src/params/Parameters.cpp`. Não edite à mão: um teste
> automático falha se ele não corresponder ao código.

O ES3 tem **263 parâmetros automatizáveis**, mais o Bypass. Todos aparecem no FL Studio e em outros
programas de música com o nome da segunda coluna.

O **ID** é a identidade permanente do parâmetro. Ele é usado nos projetos salvos e nos arquivos `.es3`, e por isso
nunca muda entre versões. Um parâmetro novo recebe um ID novo; um projeto antigo, que não o contém, usa o valor padrão.

Nos presets `.es3`, os valores podem ser escritos como aparecem no painel (`30%`, `1/16`, `250 ms`, `800 Hz`) ou em número.

## Geral

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `tune` | Tune | -50 c a 50 c | 0 c |
| `analog` | Analog | 0.000 a 1.000 | 0.000 |
| `cbd` | CBD | Off, 25%, 50%, 75%, 100% | Off |
| `glide` | Glide | 0.0 ms a 5000 ms | 0.0 ms |
| `bend_up` | Bend Range Up | 0 s a 36 s | 2 s |
| `bend_down` | Bend Range Down | link a 36 s | link |
| `key_mode` | Keyboard Mode | Poly, Mono, Legato | Poly |
| `voices` | Voices | 1 a 32 | 8 |
| `unison` | Unison | Off, On | Off |
| `osc_start` | Osc Start | free, soft, hard | free |
| `flt_reset` | Flt Reset | Off, On | Off |

## Osciladores

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `osc1_on` | Osc 1 On | Off, On | On |
| `osc1_coarse` | Osc 1 Semitone | -36 s a 36 s | 0 s |
| `osc1_fine` | Osc 1 Cent | -50 c a 50 c | 0 c |
| `osc1_wave` | Osc 1 Wave | Digiwave, Triangle, Sawtooth, Square, Pulse, Sine … FM 100% | Sawtooth |
| `osc1_digiwave` | Osc 1 Digiwave | 1 (sine) a 100 (clus8) | sine |
| `osc2_on` | Osc 2 On | Off, On | On |
| `osc2_coarse` | Osc 2 Semitone | -36 s a 36 s | 0 s |
| `osc2_fine` | Osc 2 Cent | -50 c a 50 c | 0 c |
| `osc2_wave` | Osc 2 Wave | Digiwave, Ring, Saw Sync, Square Sync, Triangle, Sawtooth, Square … Pulse 1% | Sawtooth |
| `osc2_digiwave` | Osc 2 Digiwave | 1 (sine) a 100 (clus8) | sine |
| `osc3_on` | Osc 3 On | Off, On | On |
| `osc3_coarse` | Osc 3 Semitone | -36 s a 36 s | 0 s |
| `osc3_fine` | Osc 3 Cent | -50 c a 50 c | 0 c |
| `osc3_wave` | Osc 3 Wave | Digiwave, Noise, Saw Sync, Square Sync, Triangle, Sawtooth, Square … Pulse 1% | Sawtooth |
| `osc3_digiwave` | Osc 3 Digiwave | 1 (sine) a 100 (clus8) | sine |
| `osc1_layer_triangle` | Osc 1 Layer Triangle | 0% a 100% | 0% |
| `osc1_layer_saw` | Osc 1 Layer Sawtooth | 0% a 100% | 0% |
| `osc1_layer_square` | Osc 1 Layer Square | 0% a 100% | 0% |
| `osc1_layer_sub1` | Osc 1 Layer Square -1 Oct | 0% a 100% | 0% |
| `osc1_layer_sub2` | Osc 1 Layer Square -2 Oct | 0% a 100% | 0% |

## Filtros

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `flt_on` | Filter On | Off, On | On |
| `flt_config` | Filter Config | parallel, series | series |
| `flt_blend` | Filter Blend | -1.00 a 1.00 | 0.00 |
| `flt_drive` | Filter Drive | 0.00 a 1.00 | 0.00 |
| `flt1_mode` | Filter 1 Mode | Lo, Hi, Peak, BR, BP | Lo |
| `flt1_cutoff` | Filter 1 Cutoff | 0.000 (20 Hz) a 1.000 (20480 Hz) | 1.000 |
| `flt1_res` | Filter 1 Resonance | 0.00 a 1.00 | 0.00 |
| `flt2_slope` | Filter 2 Slope | 12dB, 18dB, 24dB | 24dB |
| `flt2_fat` | Filter 2 Fat | Off, On | On |
| `flt2_cutoff` | Filter 2 Cutoff | 0.000 (20 Hz) a 1.000 (20480 Hz) | 1.000 |
| `flt2_res` | Filter 2 Resonance | 0.00 a 1.00 | 0.00 |
| `flt2_fm` | Filter 2 FM | 0.00 a 1.00 | 0.00 |
| `flt1_band` | Filter 1 Resonance Band | Auto, Wide Peak, Narrow Peak, High Shelf | Auto |
| `flt2_band` | Filter 2 Resonance Band | Auto, Wide Peak, Narrow Peak, High Shelf | Auto |

## Saída

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `volume` | Volume | -inf dB a 6.0 dB | 0.0 dB |
| `sine_level` | Sine Level | 0.000 a 1.000 | 0.000 |

## LFOs

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `lfo1_eg` | LFO 1 EG | -10000 ms a 10000 ms | OFF |
| `lfo1_rate` | LFO 1 Rate | DC a 100.00 Hz | 5.000 Hz |
| `lfo1_wave` | LFO 1 Wave | Triangle, Saw Down, Saw Up, Square +, Square +/-, Random, Random Smooth | Triangle |
| `lfo2_rate` | LFO 2 Rate | 32 bars … 1/64T, DC, 0.010 Hz … 100.00 Hz | 1.000 Hz |
| `lfo2_wave` | LFO 2 Wave | Triangle, Saw Down, Saw Up, Square +, Square +/-, Random, Random Smooth | Triangle |

## Envelopes

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `env1_attack_max_vel` | Env 1 Attack (max vel) | 0.0 ms a 10000 ms | 0.0 ms |
| `env1_attack_min_vel` | Env 1 Attack (min vel) | 0.0 ms a 10000 ms | 0.0 ms |
| `env1_decay` | Env 1 Decay/Release | 0.0 ms a 10000 ms | 170 ms |
| `env1_type` | Env 1 Type | Decay, Release | Decay |
| `env1_trigger` | Env 1 Trigger | Poly, Mono, Retrig | Poly |
| `env2_attack_max_vel` | Env 2 Attack (max vel) | 0.0 ms a 10000 ms | 0.0 ms |
| `env2_attack_min_vel` | Env 2 Attack (min vel) | 0.0 ms a 10000 ms | 0.0 ms |
| `env2_decay` | Env 2 Decay | 0.0 ms a 10000 ms | 330 ms |
| `env2_sustain` | Env 2 Sustain | 0% a 100% | 0% |
| `env2_sustain_time` | Env 2 Sustain Time | fall 0.0 ms … INF … rise 0.0 ms | INF |
| `env2_release` | Env 2 Release | 0.0 ms a 10000 ms | 110 ms |
| `env2_velocity` | Env 2 Velocity | 0% a 100% | 0% |
| `env3_attack_max_vel` | Env 3 Attack (max vel) | 0.0 ms a 10000 ms | 0.0 ms |
| `env3_attack_min_vel` | Env 3 Attack (min vel) | 0.0 ms a 10000 ms | 0.0 ms |
| `env3_decay` | Env 3 Decay | 0.0 ms a 10000 ms | 450 ms |
| `env3_sustain` | Env 3 Sustain | 0% a 100% | 100% |
| `env3_sustain_time` | Env 3 Sustain Time | fall 0.0 ms … INF … rise 0.0 ms | INF |
| `env3_release` | Env 3 Release | 0.0 ms a 10000 ms | 14 ms |
| `env3_velocity` | Env 3 Velocity | 0% a 100% | 50% |

## Efeitos

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `fx_distortion` | Distortion | off a 20.0 dB | off |
| `fx_dist_type` | Distortion Type | Soft, Hard | Soft |
| `fx_tone` | Distortion Tone | 2000 Hz a 20000 Hz | 20000 Hz |
| `fx_mod_type` | Modulation Effect | Chorus, Flanger, Phaser | Chorus |
| `fx_mod_intensity` | Modulation Intensity | 0% a 100% | 0% |
| `fx_mod_speed` | Modulation Speed | 0.10 Hz a 10.00 Hz | 0.69 Hz |

## Controladores MIDI

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `ctrl_a` | Ctrl A Assign | 0 a 127 (número do controlador MIDI) | 4 Foot |
| `ctrl_b` | Ctrl B Assign | 0 a 127 (número do controlador MIDI) | 2 Breath |
| `ctrl_c` | Ctrl C Assign | 0 a 127 (número do controlador MIDI) | 16 GP1 |
| `ctrl_d` | Ctrl D Assign | 0 a 127 (número do controlador MIDI) | 17 GP2 |
| `ctrl_e` | Ctrl E Assign | 0 a 127 (número do controlador MIDI) | 18 GP3 |
| `ctrl_f` | Ctrl F Assign | 0 a 127 (número do controlador MIDI) | 19 GP4 |

## Vector Envelope

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `vec_mode` | Vector Mode | Off, Mix, XY, Mix+XY | Off |
| `vec_solo_point` | Vector Solo Point | Off, On | Off |
| `vec_point` | Vector Selected Point | 1 a 16 | 1 |
| `vec_count` | Vector Point Count | 3 a 16 | 3 |
| `vec_sustain` | Vector Sustain Point | 1 a 16 | 2 |
| `vec_loop_point` | Vector Loop Point | 1 a 16 | 1 |
| `vec_env_mode` | Vector Env Mode | Normal, Finish | Normal |
| `vec_curve` | Vector Curve | hold+step … step+hold (21 opções) | linear |
| `vec_loop_mode` | Vector Loop Mode | Off, Forward, Backward, Alternate | Off |
| `vec_loop_rate` | Vector Loop Rate | 32 bars … 1/64T, as set, 0.012 Hz … 100.00 Hz | as set |
| `vec_loop_count` | Vector Loop Count | 1 a infinite | infinite |
| `vec_loop_smooth` | Vector Loop Smooth | 0.0 ms a 10000 ms | 0.0 ms |
| `vec_time_scale` | Vector Time Scaling | 10% a 1000% | 100% |
| `vec_x_target` | Vector X Target | alvos do Router | - off - |
| `vec_x_int` | Vector X Intensity | -1.000 a 1.000 | 0.000 |
| `vec_y_target` | Vector Y Target | alvos do Router | - off - |
| `vec_y_int` | Vector Y Intensity | -1.000 a 1.000 | 0.000 |

## Macros

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `macro_detune` | Macro Detune | -100% a +100% | 0% |
| `macro_wave` | Macro Wave | -100% a +100% | 0% |
| `macro_cutoff` | Macro Cutoff | -100% a +100% | 0% |
| `macro_reso` | Macro Reso | -100% a +100% | 0% |
| `macro_mod` | Macro Mod | -100% a +100% | 0% |
| `macro_attack` | Macro Attack | -100% a +100% | 0% |
| `macro_decay` | Macro Decay | -100% a +100% | 0% |
| `macro_sustain` | Macro Sustain | -100% a +100% | 0% |
| `macro_release` | Macro Release | -100% a +100% | 0% |

## Ajustes avançados

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `transpose` | Transpose | -24 s a 24 s | 0 s |
| `aliasing` | Aliasing | 0% a 100% | 40% |
| `vel_volume` | Velocity to Volume | 0% a 100% | 0% |
| `vel_pan` | Velocity to Pan | -100% a +100% | 0% |

## Sem efeito

Ficam na lista só para não mudar a ordem dos outros no programa de música. O valor nunca sai do padrão:

- `sound_character` (Sound Character)

## Pontos do Vector Envelope

São 16 pontos. Troque `N` pelo número do ponto, de 1 a 16. O tempo do ponto 1 não é usado.

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `vpN_time` | Point N Time | 0.0 ms a 10000 ms | 200 ms |
| `vpN_mix_x` | Point N Mix X | 0.000 a 1.000 | 0.667 |
| `vpN_mix_y` | Point N Mix Y | 0.000 a 1.000 | 0.500 |
| `vpN_pad_x` | Point N Pad X | -1.00 a 1.00 | 0.00 |
| `vpN_pad_y` | Point N Pad Y | -1.00 a 1.00 | 0.00 |

## Router

São 10 linhas. Troque `N` pelo número da linha, de 1 a 10.

| ID | Nome no programa de música | Faixa | Padrão |
|---|---|---|---|
| `modN_target` | Router N Target | alvos do Router | ver abaixo |
| `modN_source` | Router N Source | fontes do Router | ver abaixo |
| `modN_via` | Router N Via | fontes do Router | ver abaixo |
| `modN_via_inv` | Router N Via Inv | Off, On | Off |
| `modN_bypass` | Router N Bypass | Off, On | Off |
| `modN_int` | Router N Intensity | -1.000 a 1.000 | ver abaixo |
| `modN_via_int` | Router N Via Intensity | -1.000 a 1.000 | ver abaixo |

Ligações que já vêm montadas:

| Linha | Alvo | Fonte | Via | Intensidade com via no mínimo | com via no máximo |
|---|---|---|---|---|---|
| 1 | Pitch 123 | LFO1 | ModWhl | 0.000 | 0.140 |
| 2 | Cut 1+2 | ENV2 | Velo | 0.000 | 0.000 |
| 3 | Cut 1+2 | Kybd | - off - | 0.000 | 0.000 |
| 4 | Pitch 2 | ENV1 | - off - | 0.000 | 0.000 |

**Alvos:** Pitch 123, Pitch 1, Pitch 2, Pitch 3, Detune, OscWaves, Osc1Wave, Osc2Wave, Osc3Wave, OscWaveB, Osc1WaveB, Osc2WaveB, Osc3WaveB, SineLev1, OscLScle, Osc1Levl, Osc2Levl, Osc3Levl, Cutoff 1, Reso 1, Cutoff 2, Reso 2, LPF FM, Cut 1+2, Cut1inv2, FltBlend, Amp, Pan, Lfo1Asym, Lfo1Curve, LFO1Rate, Env2Atck, Env2Dec, Env2Rel, Env2Time, Env3Atck, Env3Dec, Env3Rel, Env3Time, Glide.

**Fontes:** LFO1, LFO2, ENV1, ENV2, ENV3, Pad-X, Pad-Y, Max, Kybd, Velo, Bender, ModWhl, Touch, Whl+To, Ctrl A, Ctrl B, Ctrl C, Ctrl D, Ctrl E, Ctrl F, RndN01, RndN02, SideCh.
