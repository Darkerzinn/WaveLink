"""Interface Tkinter do servidor WaveLink; importável sem abrir janela em headless."""
import contextlib
import queue
import socket
import threading


class _QueueWriter:
    """Adapta stdout/stderr do servidor para eventos consumidos pela GUI."""

    def __init__(self, events):
        self.events = events
        self.pending = ""
        self.lock = threading.Lock()

    def write(self, text):
        if not text:
            return 0
        with self.lock:
            lines = (self.pending + text).split("\n")
            self.pending = lines.pop()
            for line in lines:
                self.events.put(("log", line.rstrip("\r")))
        return len(text)

    def flush(self):
        with self.lock:
            if self.pending:
                self.events.put(("log", self.pending.rstrip("\r")))
                self.pending = ""

    def isatty(self):
        return False



def get_lan_ip():
    """Retorna o IPv4 preferido da LAN sem enviar dados de aplicação."""
    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    try:
        sock.connect(("192.0.2.1", 80))
        address = sock.getsockname()[0]
        if address and not address.startswith("127."):
            return address
    except OSError:
        pass
    finally:
        sock.close()
    try:
        for item in socket.getaddrinfo(socket.gethostname(), None, socket.AF_INET):
            address = item[4][0]
            if not address.startswith("127."):
                return address
    except OSError:
        pass
    return "Indisponível"



def launch_gui(server_module):
    """Inicia a interface nativa; enumeração e operações de servidor são em threads."""
    import tkinter as tk
    from tkinter import messagebox, ttk

    background = "#151020"
    panel = "#211831"
    accent = "#8e5aff"
    events = queue.Queue()
    state = {"server": None, "worker": None, "running": False, "closing": False}
    root = tk.Tk()
    root.title("WaveLink — Servidor para Windows")
    root.geometry("720x600")
    root.minsize(600, 500)
    root.configure(background=background)

    style = ttk.Style(root)
    try:
        style.theme_use("clam")
    except tk.TclError:
        pass
    style.configure(".", background=background, foreground="#f5f1ff", font=("Segoe UI", 10))
    style.configure("TFrame", background=background)
    style.configure("Card.TFrame", background=panel, relief="flat")
    style.configure("TLabel", background=background, foreground="#f5f1ff")
    style.configure("Card.TLabel", background=panel, foreground="#f5f1ff")
    style.configure("Title.TLabel", background=background, foreground="#ffffff", font=("Segoe UI", 20, "bold"))
    style.configure("Accent.TLabel", background=panel, foreground="#c9adff", font=("Segoe UI", 12, "bold"))
    style.configure("TButton", padding=(10, 7), background=accent, foreground="#ffffff")
    style.map("TButton", background=[("active", "#a277ff"), ("disabled", "#51465f")])
    style.configure("TEntry", fieldbackground="#f8f5ff", foreground="#17121f", padding=6)
    style.configure("TCombobox", fieldbackground="#f8f5ff", foreground="#17121f", padding=5)
    style.configure("TCombobox", selectbackground=accent, selectforeground="#ffffff")

    frame = ttk.Frame(root, padding=18)
    frame.pack(fill="both", expand=True)
    ttk.Label(frame, text="WaveLink", style="Title.TLabel").pack(anchor="w")
    ttk.Label(frame, text="Áudio do PC para o iPod pela rede local.").pack(anchor="w", pady=(2, 14))

    card = ttk.Frame(frame, style="Card.TFrame", padding=14)
    card.pack(fill="x", pady=(0, 12))
    ttk.Label(card, text="Nome do servidor", style="Card.TLabel").pack(anchor="w")
    name_var = tk.StringVar(value=socket.gethostname())
    name_entry = ttk.Entry(card, textvariable=name_var)
    name_entry.pack(fill="x", pady=(4, 11))
    ttk.Label(card, text="Saída de áudio WASAPI", style="Card.TLabel").pack(anchor="w")
    device_var = tk.StringVar(value="Saída WASAPI padrão")
    device_box = ttk.Combobox(card, textvariable=device_var, state="readonly")
    device_box.pack(fill="x", pady=(4, 8))
    devices_by_label = {}

    controls = ttk.Frame(card, style="Card.TFrame")
    controls.pack(fill="x", pady=(2, 0))
    refresh_button = ttk.Button(controls, text="Atualizar dispositivos")
    refresh_button.pack(side="left")
    start_button = ttk.Button(controls, text="Iniciar captura")
    start_button.pack(side="left", padx=8)
    stop_button = ttk.Button(controls, text="Parar captura", state="disabled")
    stop_button.pack(side="left")

    status_var = tk.StringVar(value="Parado")
    ttk.Label(frame, textvariable=status_var, font=("Segoe UI", 10, "bold")).pack(anchor="w", pady=(0, 7))

    ip_card = ttk.Frame(frame, style="Card.TFrame", padding=12)
    ip_card.pack(fill="x", pady=(0, 11))
    ip_var = tk.StringVar(value=get_lan_ip())
    ttk.Label(ip_card, text="IP deste PC na rede local", style="Card.TLabel").pack(anchor="w")
    ip_row = ttk.Frame(ip_card, style="Card.TFrame")
    ip_row.pack(fill="x", pady=(3, 2))
    ttk.Label(ip_row, textvariable=ip_var, style="Accent.TLabel").pack(side="left")
    ttk.Label(ip_row, text=f"  •  UDP {server_module.DATA_PORT}", style="Card.TLabel").pack(side="left")

    def copy_ip():
        root.clipboard_clear()
        root.clipboard_append(ip_var.get())
        status_var.set("IP copiado para a área de transferência")

    ttk.Button(ip_row, text="Copiar IP", command=copy_ip).pack(side="right")
    ttk.Label(
        ip_card,
        text="No iPod, abra Ajustes do WaveLink e informe este IPv4 e a porta UDP. Os dois aparelhos precisam estar na mesma rede local.",
        style="Card.TLabel", wraplength=650, justify="left"
    ).pack(anchor="w", pady=(7, 0))

    ttk.Label(frame, text="Estado e registros").pack(anchor="w")
    log = tk.Text(frame, height=9, state="disabled", wrap="word", background="#100d17",
                  foreground="#eee7ff", insertbackground="#ffffff", relief="flat",
                  padx=8, pady=6)
    log.pack(fill="both", expand=True, pady=(4, 0))

    def append_log(text):
        log.configure(state="normal")
        log.insert("end", text + "\n")
        log.see("end")
        log.configure(state="disabled")

    def refresh_devices():
        refresh_button.configure(state="disabled")
        status_var.set("Procurando saídas WASAPI…")

        def work():
            try:
                events.put(("devices", server_module.get_wasapi_output_devices()))
            except Exception as exc:
                events.put(("error", f"Não foi possível listar dispositivos WASAPI: {exc}"))

        threading.Thread(target=work, daemon=True).start()

    def start_capture():
        if state["running"]:
            return
        state["running"] = True
        state["closing"] = False
        chosen = devices_by_label.get(device_var.get())
        device_index = chosen["index"] if chosen else None
        server_name = name_var.get().strip() or socket.gethostname()
        start_button.configure(state="disabled")
        stop_button.configure(state="disabled")
        device_box.configure(state="disabled")
        name_entry.configure(state="disabled")
        status_var.set("Abrindo captura WASAPI…")
        append_log(f"Iniciando servidor: {server_name}")
        writer = _QueueWriter(events)

        def work():
            instance = None
            try:
                with contextlib.redirect_stdout(writer), contextlib.redirect_stderr(writer):
                    instance = server_module.WaveCueServer(server_name, device_index)
                    instance.start()
                    events.put(("server", instance))
                    if state["closing"]:
                        instance.close()
                    instance.wait()
                    writer.flush()
                events.put(("stopped", None))
            except Exception as exc:
                writer.flush()
                events.put(("error", f"Falha ao iniciar/manter o servidor: {exc}"))

        worker = threading.Thread(target=work, daemon=True)
        state["worker"] = worker
        worker.start()

    def stop_capture():
        instance = state["server"]
        if instance is None:
            return
        stop_button.configure(state="disabled")
        status_var.set("Encerrando captura…")

        def work():
            try:
                instance.close()
            except Exception as exc:
                events.put(("error", f"Aviso ao encerrar: {exc}"))

        threading.Thread(target=work, daemon=True).start()

    refresh_button.configure(command=refresh_devices)
    start_button.configure(command=start_capture)
    stop_button.configure(command=stop_capture)

    def poll_events():
        try:
            while True:
                kind, payload = events.get_nowait()
                if kind == "devices":
                    devices_by_label.clear()
                    labels = ["Saída WASAPI padrão"]
                    for item in payload:
                        label = f'{item["index"]}: {item["name"]} (canais={item["channels"]}, {item["rate"]} Hz)'
                        labels.append(label)
                        devices_by_label[label] = item
                    device_box.configure(values=labels)
                    device_var.set(labels[0])
                    status_var.set(f"{len(payload)} saída(s) WASAPI encontrada(s)")
                    append_log(f"Lista de dispositivos atualizada: {len(payload)} saída(s).")
                    refresh_button.configure(state="normal")
                elif kind == "server":
                    state["server"] = payload
                    if state["closing"]:
                        threading.Thread(target=payload.close, daemon=True).start()
                    else:
                        status_var.set(f"Capturando: {payload.capture.device_name}")
                        stop_button.configure(state="normal")
                        append_log(f"Captura ativa em {payload.capture.device_name}; UDP {server_module.DISCOVERY_PORT}/{server_module.DATA_PORT}.")
                elif kind == "log":
                    if payload:
                        append_log(payload)
                elif kind == "stopped":
                    state["server"] = None
                    state["running"] = False
                    start_button.configure(state="normal")
                    stop_button.configure(state="disabled")
                    device_box.configure(state="readonly")
                    name_entry.configure(state="normal")
                    status_var.set("Parado")
                    append_log("Servidor encerrado.")
                elif kind == "error":
                    state["server"] = None
                    state["running"] = False
                    start_button.configure(state="normal")
                    stop_button.configure(state="disabled")
                    device_box.configure(state="readonly")
                    name_entry.configure(state="normal")
                    refresh_button.configure(state="normal")
                    status_var.set("Erro")
                    append_log(payload)
                    messagebox.showerror("WaveLink", payload, parent=root)
        except queue.Empty:
            pass
        if not state["closing"]:
            root.after(100, poll_events)

    def close_window():
        state["closing"] = True
        instance = state["server"]
        if instance is not None:
            threading.Thread(target=instance.close, daemon=True).start()
        root.destroy()

    root.protocol("WM_DELETE_WINDOW", close_window)
    refresh_devices()
    root.after(100, poll_events)
    root.mainloop()
