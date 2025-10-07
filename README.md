# PROY2-PARALELA

### Compilar:
```bash
mpicc -o simulacion busquedahost.c -lm
```

### Ejecutar:
```bash
mpirun -np 4 ./simulacion       
```
Donde np es igual a la cantidad de procesos que queremos utilizar