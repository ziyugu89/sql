import tkinter as tk
from tkinter import scrolledtext, ttk
import subprocess
import threading
import sys
import os

class DatabaseGUI:
    def __init__(self, root):
        self.root = root
        self.root.title("SimpleDB GUI - C Language SQL Engine")
        self.root.geometry("800x600")

        # 尝试启动子进程
        exe_path = os.path.join(os.getcwd(), "simple_db_new.exe")
        if not os.path.exists(exe_path):
            self.show_error(f"Error: {exe_path} not found.\nPlease compile it first.")
            return

        try:
            # 启动子进程，设置 bufsize=0 确保无缓冲，universal_newlines=True 处理文本
            self.process = subprocess.Popen(
                [exe_path],
                stdin=subprocess.PIPE,
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                text=True,
                bufsize=0  # Unbuffered
            )
        except Exception as e:
            self.show_error(f"Failed to start process: {e}")
            return

        self.setup_ui()
        
        # 启动后台线程读取输出
        self.running = True
        self.read_thread = threading.Thread(target=self.read_output_loop, daemon=True)
        self.read_thread.start()

    def show_error(self, msg):
        lbl = tk.Label(self.root, text=msg, fg="red", font=("Arial", 14))
        lbl.pack(pady=20)

    def setup_ui(self):
        # 顶部输入区
        input_frame = ttk.Frame(self.root, padding="10")
        input_frame.pack(fill=tk.X)

        ttk.Label(input_frame, text="SQL Command:").pack(side=tk.LEFT)
        
        self.cmd_entry = ttk.Entry(input_frame, font=("Consolas", 11))
        self.cmd_entry.pack(side=tk.LEFT, fill=tk.X, expand=True, padx=5)
        self.cmd_entry.bind("<Return>", self.send_command)

        send_btn = ttk.Button(input_frame, text="Execute", command=self.send_command)
        send_btn.pack(side=tk.LEFT)

        # 中间输出区
        self.output_area = scrolledtext.ScrolledText(
            self.root, 
            state='disabled', 
            font=("Consolas", 10),
            bg="#1e1e1e", 
            fg="#d4d4d4",
            insertbackground="white"
        )
        self.output_area.pack(fill=tk.BOTH, expand=True, padx=10, pady=5)

        # 底部帮助/状态
        help_frame = ttk.Frame(self.root, padding="5")
        help_frame.pack(fill=tk.X)
        help_text = "Supported: insert <id> <user> <email> | select | select where id = <id> | delete where id = <id> | .help | .exit"
        ttk.Label(help_frame, text=help_text, foreground="gray").pack(side=tk.LEFT)

        self.status_var = tk.StringVar(value="Connected")
        ttk.Label(help_frame, textvariable=self.status_var, relief=tk.SUNKEN).pack(side=tk.RIGHT)

        # 初始聚焦
        self.cmd_entry.focus_set()

    def send_command(self, event=None):
        if not self.process:
            return
            
        cmd = self.cmd_entry.get().strip()
        if not cmd:
            return

        # 显示用户输入的命令
        self.append_output(f"> {cmd}\n", "input")
        self.cmd_entry.delete(0, tk.END)

        try:
            # 发送命令到子进程 stdin
            self.process.stdin.write(cmd + "\n")
            self.process.stdin.flush()
            
            if cmd == ".exit":
                self.root.after(1000, self.root.quit)
                
        except Exception as e:
            self.append_output(f"Error sending command: {e}\n", "error")

    def read_output_loop(self):
        """后台线程：逐字符读取 stdout 以便实时显示"""
        while self.running and self.process.poll() is None:
            try:
                # 逐个字符读取，确保能捕获 'db > ' 这种没有换行符的提示
                char = self.process.stdout.read(1)
                if not char:
                    break
                
                # 累积字符并在主线程更新 UI
                self.root.after(0, self.append_output, char)
            except Exception:
                break
        
        self.root.after(0, self.status_var.set, "Disconnected")

    def append_output(self, text, tag=None):
        self.output_area.config(state='normal')
        self.output_area.insert(tk.END, text, tag)
        self.output_area.see(tk.END)
        self.output_area.config(state='disabled')

    def on_close(self):
        self.running = False
        if self.process:
            try:
                self.process.stdin.write(".exit\n")
                self.process.terminate()
            except:
                pass
        self.root.destroy()

if __name__ == "__main__":
    root = tk.Tk()
    app = DatabaseGUI(root)
    root.protocol("WM_DELETE_WINDOW", app.on_close)
    root.mainloop()
