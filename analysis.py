import pandas as pd
import numpy as np
import os
import tkinter as tk
from tkinter import filedialog, messagebox

def process_benchmarks():
    root = tk.Tk()
    root.withdraw()
    target_dir = filedialog.askdirectory(title="Select a Benchmark Run Folder")
    if not target_dir: return

    densities =[1000, 4000, 16000, 64000, 256000]
    modes = ['Nanite', 'Traditional']
    
    spss_master_rows = [{} for _ in range(10)] 
    summary_results =[]

    try:
        for mode in modes:
            for density in densities:
                all_config_frames =[] 
                
                for trial in range(10):
                    file_pattern = f"{mode}_D{density}_T{trial}.csv"
                    file_path = os.path.join(target_dir, file_pattern)
                    
                    if os.path.exists(file_path):
                        df = pd.read_csv(file_path)
                        all_config_frames.append(df)
                        
                        trial_avg = df.mean()
                        
                        prefix = f"{mode}_{density}"
                        
                        spss_master_rows[trial][f"{prefix}_CPU"] = trial_avg['DrawThread_ms']
                        spss_master_rows[trial][f"{prefix}_GPU"] = trial_avg['GPU_ms']
                        spss_master_rows[trial][f"{prefix}_VRAM"] = trial_avg['VRAM_mb'] 
                        spss_master_rows[trial][f"{prefix}_SYS"] = trial_avg['SystemRAM_mb'] 
                        spss_master_rows[trial][f"{prefix}_Mean"] = trial_avg['FrameTime_ms']
                        spss_master_rows[trial][f"{prefix}_P99"] = df['FrameTime_ms'].quantile(0.99)

                if all_config_frames:
                    full_df = pd.concat(all_config_frames)
                    summary_results.append({
                        'Mode': mode, 
                        'Density': density,
                        'Mean_ms': full_df['FrameTime_ms'].mean(),
                        'P99_ms': full_df['FrameTime_ms'].quantile(0.99),
                        'GPU_Avg': full_df['GPU_ms'].mean(),
                        'VRAM_Avg': full_df['VRAM_mb'].mean(),
                        'SysRAM_Avg': full_df['SystemRAM_mb'].mean()
                    })

        spss_df = pd.DataFrame(spss_master_rows)
        spss_output_path = os.path.join(target_dir, 'Data_for_SPSS_Master.csv')
        spss_df.to_csv(spss_output_path, index_label='Trial')
        
        summary_path = os.path.join(target_dir, 'Benchmark_Summary.csv')
        pd.DataFrame(summary_results).to_csv(summary_path, index=False)
        
        messagebox.showinfo("Success", f"Created {len(spss_df.columns)} columns.\nSaved to:\n{spss_output_path}")

    except Exception as e:
        messagebox.showerror("Error", f"Python Error: {str(e)}")

if __name__ == "__main__":
    process_benchmarks()