* Encoding: UTF-8.

/* 1. CPU DRAW THREAD ANALYSIS */
GLM Nanite_1000_CPU Nanite_4000_CPU Nanite_16000_CPU Nanite_64000_CPU Nanite_256000_CPU 
    Traditional_1000_CPU Traditional_4000_CPU Traditional_16000_CPU Traditional_64000_CPU Traditional_256000_CPU
  /WSFACTOR=System 2 Instances 5 
  /MEASURE=CPU_Render_Thread_Time_ms
  /PLOT=PROFILE(Instances*System) TYPE=LINE
  /PRINT=ETASQ DESCRIPTIVE
  /WSDESIGN=System Instances System*Instances.

/* 2. GPU PERFORMANCE ANALYSIS */
GLM Nanite_1000_GPU Nanite_4000_GPU Nanite_16000_GPU Nanite_64000_GPU Nanite_256000_GPU 
    Traditional_1000_GPU Traditional_4000_GPU Traditional_16000_GPU Traditional_64000_GPU Traditional_256000_GPU
  /WSFACTOR=System 2 Instances 5 
  /MEASURE=GPU_Frame_Time_ms
  /PLOT=PROFILE(Instances*System) TYPE=LINE
  /PRINT=ETASQ DESCRIPTIVE
  /WSDESIGN=System Instances System*Instances.

/* 3. ASSET VRAM ANALYSIS */
GLM Nanite_1000_VRAM Nanite_4000_VRAM Nanite_16000_VRAM Nanite_64000_VRAM Nanite_256000_VRAM 
    Traditional_1000_VRAM Traditional_4000_VRAM Traditional_16000_VRAM Traditional_64000_VRAM Traditional_256000_VRAM
  /WSFACTOR=System 2 Instances 5 
  /MEASURE=VRAM_Usage_MB
  /PLOT=PROFILE(Instances*System) TYPE=LINE
  /PRINT=ETASQ DESCRIPTIVE
  /WSDESIGN=System Instances System*Instances.

/* 4. SYSTEM RAM OVERHEAD ANALYSIS */
GLM Nanite_1000_SYS Nanite_4000_SYS Nanite_16000_SYS Nanite_64000_SYS Nanite_256000_SYS 
    Traditional_1000_SYS Traditional_4000_SYS Traditional_16000_SYS Traditional_64000_SYS Traditional_256000_SYS
  /WSFACTOR=System 2 Instances 5 
  /MEASURE=System_RAM_Usage_MB
  /PLOT=PROFILE(Instances*System) TYPE=LINE
  /PRINT=ETASQ DESCRIPTIVE
  /WSDESIGN=System Instances System*Instances.

/* 5. MEAN FRAME TIME ANALYSIS */
GLM Nanite_1000_Mean Nanite_4000_Mean Nanite_16000_Mean Nanite_64000_Mean Nanite_256000_Mean 
    Traditional_1000_Mean Traditional_4000_Mean Traditional_16000_Mean Traditional_64000_Mean Traditional_256000_Mean
  /WSFACTOR=System 2 Instances 5 
  /MEASURE=Mean_Frame_Time_ms
  /PLOT=PROFILE(Instances*System) TYPE=LINE
  /PRINT=ETASQ DESCRIPTIVE
  /WSDESIGN=System Instances System*Instances.

/* 6. RENDERING STABILITY (P99) ANALYSIS */
GLM Nanite_1000_P99 Nanite_4000_P99 Nanite_16000_P99 Nanite_64000_P99 Nanite_256000_P99 
    Traditional_1000_P99 Traditional_4000_P99 Traditional_16000_P99 Traditional_64000_P99 Traditional_256000_P99
  /WSFACTOR=System 2 Instances 5 
  /MEASURE=p99_Frame_Time_ms
  /PLOT=PROFILE(Instances*System) TYPE=LINE
  /PRINT=ETASQ DESCRIPTIVE
  /WSDESIGN=System Instances System*Instances.