from pathlib import Path
import sys, json, secrets, shutil
sys.path.insert(0,str(Path('work/audio-measure-env').resolve()))
import numpy as np
import soundfile as sf
import pyloudnorm as pyln
rate=48000
raw=Path(sys.argv[1] if len(sys.argv)>1 else 'work/audit-renders')
out=Path(sys.argv[2] if len(sys.argv)>2 else 'Listening-1.2');out.mkdir(exist_ok=True)
names={'reference':'01_Reference','tolerance':'02_Tolerance_100','heat':'03_Tolerance_HEAT_Drive_2','legacy':'04_Legacy_1.1_Tolerance_100'}
audio={k:np.fromfile(raw/f'{k}.f32',dtype='<f4').reshape(-1,2).astype(np.float64) for k in names}
meter=pyln.Meter(rate)
before={k:float(meter.integrated_loudness(v)) for k,v in audio.items()}
peak={k:float(20*np.log10(np.max(np.abs(v)))) for k,v in audio.items()}
target=min(-20.0,min(before[k]-1.5-peak[k] for k in names))
results={}
for k,v in audio.items():
 gain=target-before[k];v=v*10**(gain/20)
 filename=out/f'{names[k]}.wav';sf.write(filename,v,rate,subtype='FLOAT')
 reread,_=sf.read(filename)
 loud=float(meter.integrated_loudness(reread));p=float(20*np.log10(np.max(np.abs(reread))))
 assert abs(loud-target)<.05 and p<-1.49,(k,loud,p,target)
 mid=(reread[:,0]+reread[:,1])*.5
 corr=float(np.corrcoef(reread.T)[0,1])
 results[k]={'file':filename.name,'original_LUFS':before[k],'constant_gain_db':gain,'matched_LUFS':loud,'sample_peak_dbfs':p,'correlation':corr,'mono_rms_dbfs':float(20*np.log10(np.sqrt(np.mean(mid**2))))}
(out/'measurements.json').write_text(json.dumps({'rate':rate,'target_LUFS':target,'method':'pyloudnorm 0.2.0 BS.1770-4 integrated; only constant gain, no limiting/compression','synthetic_stems':32,'seconds':12,'results':results},indent=2),encoding='utf-8')
key={}
for pair,items in {'Tolerance': ['reference','tolerance'],'Revision': ['legacy','tolerance'],'HEAT':['tolerance','heat']}.items():
 secrets.SystemRandom().shuffle(items)
 for label,k in zip(['A','B'],items):
  name=f'Blind_{pair}_{label}.wav';shutil.copyfile(out/results[k]['file'],out/name);key[name]=results[k]['file']
(out/'OPEN_AFTER_LISTENING.json').write_text(json.dumps(key,indent=2),encoding='utf-8')
guide=f'''ESCUCHA A IGUAL SONORIDAD - CONSOLE LINK 1.2

Mezcla sintetica reproducible, 32 pistas, 12 segundos, 48 kHz.
No son grabaciones de una SSL ni material del usuario.
Todos los archivos: {target:.2f} LUFS integrados, igualados exclusivamente
con ganancia constante. No hay limitador, compresion ni normalizacion
de picos. Medicion pyloudnorm 0.2.0 (BS.1770-4). WAV float32.

01 Reference: Channel Tolerance 0, HEAT Drive 0, Buss HPF22 activo.
02 Tolerance: mismo circuito auxiliar; Tolerance 100, HEAT Drive 0.
03 HEAT: Tolerance 100 y HEAT Drive +2 / Tone 0 desde Buss.
04 Legacy: reconstruccion del algoritmo Tolerance 1.1, mismos IDs y
L/R LINK OFF que en 02, mismos DC/HPF auxiliares, sin HEAT.
Slew, X-Talk, Mono, Delta y Level Match apagados. Todos los ejemplos
usan L/R LINK OFF deliberadamente para examinar diferencias de fase.
El ajuste de fabrica nuevo LINK ON es aun mas conservador.

PRUEBA CIEGA
Escucha cada pareja Blind_*_A y Blind_*_B alternando desde el mismo
punto de reproduccion en el DAW, con los faders a 0 y sin otros efectos.
Anota por separado: puedo distinguirlos / prefiero A / prefiero B /
no tengo preferencia. Repite en mono al mismo volumen de monitor.
No abras OPEN_AFTER_LISTENING.json hasta haber anotado tu respuesta.
Es una prueba de preferencia ciega A/B, no un protocolo ABX estadistico.

Tolerance: comprueba cuanto aporta sin saturacion.
Revision: comprueba imagen, ataque y suma mono entre algoritmos.
HEAT: comprueba el color a igual sonoridad, evitando preferir mas volumen.

No existe una respuesta correcta de gusto. Si no distingues una pareja
o prefieres la referencia, estos archivos no prueban una mejora musical.
La evidencia de fase/CPU/estado esta separada en Validation/Review-1.2.
No demuestran que mejore todas las mezclas: hay que repetir con tu musica.
'''
(out/'LISTEN_FIRST.txt').write_text(guide,encoding='utf-8')
print('PASS: 4 labelled renders + 3 randomized blind A/B pairs; matched LUFS within 0.05; no peak exceeds -1.5 dBFS')
for k,v in results.items(): print(k,round(v['matched_LUFS'],3),'LUFS',round(v['sample_peak_dbfs'],3),'dBFS peak')
