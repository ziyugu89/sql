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
                text=True
                # bufsize=0 removed for compatibility with text=True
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
        # Configure styles
        style = ttk.Style()
        style.theme_use('clam')  # Use a cleaner theme if available
        
        # Define colors and fonts
        bg_color = "#f0f0f0"
        accent_color = "#007acc"
        text_color = "#333333"
        console_bg = "#1e1e1e"
        console_fg = "#d4d4d4"
        
        self.root.configure(bg=bg_color)
        
        style.configure("TFrame", background=bg_color)
        style.configure("TLabel", background=bg_color, foreground=text_color, font=("Segoe UI", 10))
        style.configure("TButton", font=("Segoe UI", 10))
        style.configure("Header.TLabel", font=("Segoe UI", 14, "bold"), foreground=accent_color)
        
        # Main Layout: Sidebar (Left) + Content (Right)
        main_paned = ttk.PanedWindow(self.root, orient=tk.HORIZONTAL)
        main_paned.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)
        
        # --- Sidebar ---
        sidebar = ttk.Frame(main_paned, width=200, padding="10")
        main_paned.add(sidebar, weight=1)
        
        ttk.Label(sidebar, text="SimpleDB", style="Header.TLabel").pack(pady=(0, 20))
        
        # Sidebar Actions
        ttk.Label(sidebar, text="Quick Actions", font=("Segoe UI", 10, "bold")).pack(anchor="w", pady=(0, 5))
        
        self.create_sidebar_btn(sidebar, "Show Tables", ".tables")
        self.create_sidebar_btn(sidebar, "List Users", "select * from users") # Simulation
        self.create_sidebar_btn(sidebar, "Transaction Begin", ".begin")
        self.create_sidebar_btn(sidebar, "Commit", ".commit")
        self.create_sidebar_btn(sidebar, "Rollback", ".rollback")
        
        ttk.Separator(sidebar, orient=tk.HORIZONTAL).pack(fill=tk.X, pady=15)
        
        ttk.Button(sidebar, text="Features Guide", command=self.show_features_help).pack(fill=tk.X, pady=5)
        ttk.Button(sidebar, text="Clear Console", command=self.clear_console).pack(fill=tk.X, pady=5)
        
        # --- Content Area (Right) ---
        content_frame = ttk.Frame(main_paned, padding="10")
        main_paned.add(content_frame, weight=4)
        
        # Output Area
        output_frame = ttk.LabelFrame(content_frame, text="Console Output", padding="2")
        output_frame.pack(fill=tk.BOTH, expand=True, pady=(0, 10))
        
        self.output_area = scrolledtext.ScrolledText(
            output_frame, 
            state='disabled', 
            font=("Consolas", 11),
            bg=console_bg, 
            fg=console_fg,
            insertbackground="white",
            padx=10, pady=10,
            borderwidth=0,
            highlightthickness=0
        )
        self.output_area.pack(fill=tk.BOTH, expand=True)
        
        # Configure Output Tags
        self.output_area.tag_config("input", foreground="#ffffff", font=("Consolas", 11, "bold"))
        self.output_area.tag_config("error", foreground="#ff6b6b")

        # Input Area
        input_container = ttk.Frame(content_frame)
        input_container.pack(fill=tk.X)
        
        ttk.Label(input_container, text="SQL >", font=("Consolas", 12, "bold")).pack(side=tk.LEFT, padx=(0, 5))
        
        self.cmd_entry = ttk.Entry(input_container, font=("Consolas", 12))
        self.cmd_entry.pack(side=tk.LEFT, fill=tk.X, expand=True)
        self.cmd_entry.bind("<Return>", self.send_command)
        
        send_btn = ttk.Button(input_container, text="Run", command=self.send_command)
        send_btn.pack(side=tk.LEFT, padx=(5, 0))
        
        # Status Bar
        self.status_var = tk.StringVar(value="Ready")
        status_bar = ttk.Label(self.root, textvariable=self.status_var, relief=tk.SUNKEN, anchor="w", padding=(5, 2), background="#e0e0e0", font=("Segoe UI", 9))
        status_bar.pack(side=tk.BOTTOM, fill=tk.X)

        # Initial Focus
        self.cmd_entry.focus_set()

    def create_sidebar_btn(self, parent, text, command_str):
        btn = ttk.Button(parent, text=text, command=lambda: self.insert_command(command_str))
        btn.pack(fill=tk.X, pady=2)

    def insert_command(self, cmd):
        self.cmd_entry.delete(0, tk.END)
        self.cmd_entry.insert(0, cmd)
        self.cmd_entry.focus_set()

    def clear_console(self):
        self.output_area.config(state='normal')
        self.output_area.delete(1.0, tk.END)
        self.output_area.config(state='disabled')


    def show_features_help(self):
        top = tk.Toplevel(self.root)
        top.title("12 Features Guide")
        top.geometry("600x700")
        
        txt = scrolledtext.ScrolledText(top, font=("Consolas", 10), padx=10, pady=10)
        txt.pack(fill=tk.BOTH, expand=True)
        
        guide_text = """
=== 12 Implemented Features & Usage ===

1. Multi-table Support (One file per table)
   - Usage: .open <filename.db> (Switch/Create DB file)
   - Impl: db_open / main loop

2. Table Operations (DDL - Fields)
   - Note: Simplified as fixed schema in this version (id, username, email).
   - Real DDL simulated via CREATE TABLE (creates file) and DROP TABLE.

3. Insert & Select
   - insert <id> <user> <email>
   - select

4. DDL Implementation
   - create table <name> (creates name.db)
   - drop table <name> (deletes name.db)

5. DML Implementation (Update/Delete with WHERE)
   - update <id> <new_user> <new_email>
   - delete where id = <id>
   - delete where username like <pattern>

6. DCL Implementation (User/Permissions)
   - .create_user <username> <password> <role>
   - .delete_user <username>
   - .grant <user> <permission>
   - .revoke <user> <permission>

7. Advanced Query (Single Table)
   - Range: select where id > 10
   - Like: select where username like %user%
   - Group By: select group by username
   - Order By: select order by id desc

8. Multi-table Query
   - .join <t1.db> <t2.db> (Nested loop join on ID)

9. GUI Interface
   - You are using it! (Python Tkinter wrapper)

10. Backup & Restore
    - .backup <filename.bak>
    - .restore <filename.bak>

11. Transactions
    - .begin (Starts transaction - backups current DB)
    - .commit (Commits - deletes backup)
    - .rollback (Rollbacks - restores from backup)

12. Other Features
    - .tables (List all .db files)
    - .btree (Show internal tree structure)
"""
        txt.insert(tk.END, guide_text)
        txt.config(state='disabled')


    def send_command(self, event=None):
        if not self.process:
            return
            
        cmd = self.cmd_entry.get().strip()
        if not cmd:
            return

        # 显示用户输入的命令
        self.append_output(f"{cmd}\n", "input")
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
