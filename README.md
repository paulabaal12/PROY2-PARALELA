# PROY2-PARALELA

### Compilar:

**V1:**
```bash
mpicc -o simulacion busquedahost.c -lm
```

**V2**
```bash
Make
```

### Ejecutar:

**V1:**
```bash
mpirun -np 4 ./simulacion    
```

**V2**
```bash
mpirun -np 4 ./hostname_search

```
Donde np es igual a la cantidad de procesos que queremos utilizar