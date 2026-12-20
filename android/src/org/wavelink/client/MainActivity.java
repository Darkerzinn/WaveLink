package org.wavelink.client;

import android.app.Activity;
import android.content.Context;
import android.content.SharedPreferences;
import android.content.pm.PackageManager;
import android.graphics.Color;
import android.graphics.Typeface;
import android.net.wifi.WifiManager;
import android.media.AudioFormat;
import android.media.AudioManager;
import android.media.AudioTrack;
import android.os.Build;
import android.os.Bundle;
import android.os.Handler;
import android.view.Gravity;
import android.view.View;
import android.view.Window;
import android.widget.Button;
import android.widget.CompoundButton;
import android.widget.EditText;
import android.widget.ImageView;
import android.widget.LinearLayout;
import android.widget.TextView;
import android.widget.Switch;

import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.Inet4Address;
import java.net.InetAddress;
import java.net.SocketTimeoutException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.Charset;

public class MainActivity extends Activity {
    static final String GROUP = "239.255.74.73";
    static final String QUERY = "WAVECUE_DISCOVER_V1";
    static final int DISCOVERY = 49770;
    static final int DEFAULT_PORT = 49771;
    private static final int REQUEST_LOCAL_NETWORK = 4107;
    private static final String NEARBY_WIFI_PERMISSION = "android.permission.NEARBY_WIFI_DEVICES";

    final Handler ui = new Handler();
    SharedPreferences prefs;
    LinearLayout root;
    EditText ipField;
    EditText portField;
    TextView status;
    TextView serverName;
    Button action;
    boolean settings = false;
    boolean dark = false;
    boolean active = false;
    boolean discover = true;
    boolean requestPending = false;
    String ip = "";
    String name = "";
    int port = DEFAULT_PORT;
    Worker worker;
    WifiManager.MulticastLock multicastLock;

    int bg;
    int fg;
    int muted;
    int card;

    @Override
    public void onCreate(Bundle state) {
        super.onCreate(state);
        prefs = getSharedPreferences("wavelink", 0);
        ip = prefs.getString("ip", "");
        port = prefs.getInt("port", DEFAULT_PORT);
        discover = prefs.getBoolean("discover", true);
        dark = prefs.getBoolean("dark", false);
        applyPalette();
        showMain();
    }

    void applyPalette() {
        bg = dark ? Color.rgb(20, 20, 20) : Color.WHITE;
        fg = dark ? Color.rgb(245, 245, 245) : Color.rgb(28, 28, 28);
        muted = dark ? Color.rgb(184, 184, 184) : Color.rgb(92, 92, 92);
        card = dark ? Color.rgb(37, 37, 37) : Color.rgb(248, 248, 248);

        Window window = getWindow();
        if (Build.VERSION.SDK_INT >= 21) {
            int statusBarColor = bg;
            if (Build.VERSION.SDK_INT < 23 && !dark) {
                statusBarColor = Color.rgb(32, 32, 32);
            }
            window.setStatusBarColor(statusBarColor);
            // A dark monochrome navigation bar keeps the legacy white system buttons legible.
            window.setNavigationBarColor(dark ? Color.rgb(20, 20, 20) : Color.rgb(32, 32, 32));
        }
        if (Build.VERSION.SDK_INT >= 23) {
            int flags = dark ? 0 : View.SYSTEM_UI_FLAG_LIGHT_STATUS_BAR;
            window.getDecorView().setSystemUiVisibility(flags);
        }
    }

    TextView text(String value, int size, boolean bold) {
        TextView view = new TextView(this);
        view.setText(value);
        view.setTextSize(size);
        view.setTextColor(fg);
        if (bold) {
            view.setTypeface(null, Typeface.BOLD);
        }
        return view;
    }

    LinearLayout column() {
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        return layout;
    }

    void prepareRoot(LinearLayout layout) {
        layout.setBackgroundColor(bg);
        layout.setPadding(24, 18, 24, 24);
        // API 16+ applies the status/navigation insets, including Android 15/16 edge-to-edge.
        if (Build.VERSION.SDK_INT >= 16) {
            layout.setFitsSystemWindows(true);
        }
    }

    void showMain() {
        settings = false;
        applyPalette();
        root = column();
        prepareRoot(root);
        setContentView(root);

        LinearLayout top = new LinearLayout(this);
        top.setGravity(Gravity.CENTER_VERTICAL);

        ImageView logo = new ImageView(this);
        int iconResource = getResources().getIdentifier("ic_launcher", "mipmap", getPackageName());
        if (iconResource != 0) {
            logo.setImageResource(iconResource);
        }
        logo.setScaleType(ImageView.ScaleType.FIT_CENTER);
        LinearLayout.LayoutParams logoParams = new LinearLayout.LayoutParams(42, 42);
        logoParams.rightMargin = 12;
        top.addView(logo, logoParams);

        TextView title = text("WaveLink", 28, true);
        top.addView(title, new LinearLayout.LayoutParams(0, -2, 1));

        Button gear = new Button(this);
        gear.setText("⚙");
        gear.setTextColor(fg);
        gear.setBackgroundColor(Color.TRANSPARENT);
        top.addView(gear);
        gear.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                showSettings();
            }
        });
        root.addView(top);

        TextView subtitle = text("Áudio na sua rede local", 15, false);
        subtitle.setTextColor(muted);
        root.addView(subtitle);

        LinearLayout box = column();
        box.setBackgroundColor(card);
        box.setPadding(20, 20, 20, 20);
        LinearLayout.LayoutParams boxParams = new LinearLayout.LayoutParams(-1, -2);
        boxParams.topMargin = 30;
        root.addView(box, boxParams);

        box.addView(text("SERVIDOR", 12, true));
        serverName = text(name.length() == 0 ? "Nenhum servidor conectado" : name, 21, true);
        serverName.setPadding(0, 12, 0, 4);
        box.addView(serverName);

        status = text(active ? "Conectando…" : "Pronto para conectar", 15, false);
        status.setTextColor(muted);
        box.addView(status);

        action = new Button(this);
        action.setText(active ? "Parar" : "Conectar");
        LinearLayout.LayoutParams actionParams = new LinearLayout.LayoutParams(-1, -2);
        actionParams.topMargin = 16;
        root.addView(action, actionParams);
        action.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                if (active) {
                    stop();
                } else {
                    start();
                }
            }
        });

        TextView hint = text("Descoberta automática via multicast. Se a rede bloquear multicast, configure o IP do servidor em Ajustes.", 14, false);
        hint.setTextColor(muted);
        hint.setPadding(2, 20, 2, 0);
        root.addView(hint);
    }

    EditText field(String value, String hint, int inputType) {
        EditText field = new EditText(this);
        field.setSingleLine(true);
        field.setText(value);
        field.setHint(hint);
        field.setInputType(inputType);
        field.setTextColor(fg);
        field.setHintTextColor(muted);
        return field;
    }

    void showSettings() {
        settings = true;
        applyPalette();
        root = column();
        prepareRoot(root);
        setContentView(root);

        LinearLayout header = new LinearLayout(this);
        header.setGravity(Gravity.CENTER_VERTICAL);
        Button back = new Button(this);
        back.setText("‹");
        back.setTextColor(fg);
        back.setBackgroundColor(Color.TRANSPARENT);
        header.addView(back);
        TextView title = text("Ajustes", 25, true);
        header.addView(title);
        root.addView(header);
        back.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                save();
                showMain();
            }
        });

        root.addView(text("Endereço IPv4 do servidor", 15, true));
        ipField = field(ip, "Ex.: 192.168.1.20", android.text.InputType.TYPE_CLASS_TEXT);
        root.addView(ipField);

        root.addView(text("Porta UDP", 15, true));
        portField = field(String.valueOf(port), "49771", android.text.InputType.TYPE_CLASS_NUMBER);
        root.addView(portField);

        Switch discoverySwitch = new Switch(this);
        discoverySwitch.setText("Descoberta automática");
        discoverySwitch.setTextColor(fg);
        discoverySwitch.setChecked(discover);
        root.addView(discoverySwitch);
        discoverySwitch.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton button, boolean checked) {
                discover = checked;
            }
        });

        Switch darkSwitch = new Switch(this);
        darkSwitch.setText("Modo escuro");
        darkSwitch.setTextColor(fg);
        darkSwitch.setChecked(dark);
        root.addView(darkSwitch);
        darkSwitch.setOnCheckedChangeListener(new CompoundButton.OnCheckedChangeListener() {
            @Override
            public void onCheckedChanged(CompoundButton button, boolean checked) {
                dark = checked;
                applyPalette();
                root.setBackgroundColor(bg);
                showSettings();
            }
        });

        Button saveButton = new Button(this);
        saveButton.setText("Salvar");
        root.addView(saveButton);
        saveButton.setOnClickListener(new View.OnClickListener() {
            @Override
            public void onClick(View view) {
                save();
                showMain();
            }
        });

        TextView note = text("O IP manual é usado como alternativa quando a descoberta não encontra um servidor.", 14, false);
        note.setTextColor(muted);
        note.setPadding(0, 18, 0, 0);
        root.addView(note);
    }

    void save() {
        if (ipField != null) {
            ip = ipField.getText().toString().trim();
            try {
                port = Integer.parseInt(portField.getText().toString().trim());
                if (port < 1 || port > 65535) {
                    port = DEFAULT_PORT;
                }
            } catch (Exception ignored) {
                port = DEFAULT_PORT;
            }
        }
        prefs.edit().putString("ip", ip).putInt("port", port)
                .putBoolean("discover", discover).putBoolean("dark", dark).apply();
        ipField = null;
        portField = null;
    }

    void start() {
        if (settings || requestPending) {
            return;
        }
        if (Build.VERSION.SDK_INT >= 33 &&
                checkCallingOrSelfPermission(NEARBY_WIFI_PERMISSION) != PackageManager.PERMISSION_GRANTED) {
            requestPending = true;
            status.setText("Permita Dispositivos próximos para acessar a rede local.");
            requestPermissions(new String[] { NEARBY_WIFI_PERMISSION }, REQUEST_LOCAL_NETWORK);
            return;
        }
        startConnection();
    }

    void startConnection() {
        active = true;
        name = "";
        if (action != null) {
            action.setText("Parar");
        }
        if (status != null) {
            status.setText("Procurando servidor…");
        }
        worker = new Worker(ip, port, discover);
        worker.start();
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grantResults) {
        super.onRequestPermissionsResult(requestCode, permissions, grantResults);
        if (requestCode == REQUEST_LOCAL_NETWORK) {
            requestPending = false;
            if (grantResults.length > 0 && grantResults[0] == PackageManager.PERMISSION_GRANTED) {
                startConnection();
            } else if (status != null) {
                status.setText("A permissão de rede local foi negada. Autorize Dispositivos próximos para conectar.");
            }
        }
    }

    void stop() {
        active = false;
        if (worker != null) {
            worker.stopWork();
        }
        if (multicastLock != null && multicastLock.isHeld()) {
            multicastLock.release();
        }
        if (!settings) {
            showMain();
        }
    }

    void report(final String message, final String server) {
        ui.post(new Runnable() {
            @Override
            public void run() {
                if (!active) {
                    return;
                }
                status.setText(message);
                if (server.length() > 0) {
                    name = server;
                    serverName.setText(server);
                }
            }
        });
    }

    @Override
    public void onBackPressed() {
        if (settings) {
            save();
            showMain();
        } else if (active) {
            stop();
        } else {
            super.onBackPressed();
        }
    }

    class Worker extends Thread {
        volatile boolean run = true;
        final String manual;
        final int manualPort;
        final boolean doDiscover;
        DatagramSocket sock;
        AudioTrack track;
        boolean seqSet = false;
        long lastSeq;

        Worker(String manualIp, int manualServerPort, boolean useDiscovery) {
            manual = manualIp;
            manualPort = manualServerPort;
            doDiscover = useDiscovery;
            setName("WaveLink-UDP");
        }

        void stopWork() {
            run = false;
            interrupt();
            if (sock != null) {
                sock.close();
            }
            if (track != null) {
                try {
                    track.stop();
                    track.release();
                } catch (Exception ignored) {
                }
            }
        }

        void sendSubscribe(InetAddress address, int serverPort) throws Exception {
            byte[] packet = {'W', 'V', 'C', '1', 1, 1, 0, 0};
            sock.send(new DatagramPacket(packet, packet.length, address, serverPort));
        }

        @Override
        public void run() {
            try {
                sock = new DatagramSocket();
                sock.setSoTimeout(500);
                InetAddress target = null;
                int targetPort = manualPort;
                String discoveredName = "";

                if (doDiscover) {
                    try {
                        WifiManager manager = (WifiManager) getApplicationContext().getSystemService(Context.WIFI_SERVICE);
                        multicastLock = manager.createMulticastLock("wavelink-discovery");
                        multicastLock.setReferenceCounted(false);
                        multicastLock.acquire();
                    } catch (Exception ignored) {
                    }

                    long end = System.currentTimeMillis() + 4500;
                    byte[] query = QUERY.getBytes(Charset.forName("US-ASCII"));
                    InetAddress group = InetAddress.getByName(GROUP);
                    while (run && target == null && System.currentTimeMillis() < end) {
                        sock.send(new DatagramPacket(query, query.length, group, DISCOVERY));
                        long until = System.currentTimeMillis() + 1000;
                        while (run && target == null && System.currentTimeMillis() < until) {
                            try {
                                byte[] responseBytes = new byte[512];
                                DatagramPacket response = new DatagramPacket(responseBytes, responseBytes.length);
                                sock.receive(response);
                                String responseText = new String(responseBytes, 0, response.getLength(), Charset.forName("UTF-8"));
                                String prefix = "WAVECUE_SERVER_V1|";
                                if (responseText.startsWith(prefix)) {
                                    int separator = responseText.indexOf('|', prefix.length());
                                    if (separator > 0) {
                                        int responsePort = Integer.parseInt(responseText.substring(prefix.length(), separator));
                                        String responseName = responseText.substring(separator + 1);
                                        if (responsePort == DEFAULT_PORT && responseName.indexOf('|') < 0 &&
                                                responseName.indexOf('\n') < 0 && responseName.indexOf('\r') < 0 &&
                                                response.getAddress() instanceof Inet4Address) {
                                            target = response.getAddress();
                                            targetPort = responsePort;
                                            discoveredName = responseName;
                                        }
                                    }
                                }
                            } catch (SocketTimeoutException ignored) {
                            } catch (Exception ignored) {
                            }
                        }
                    }
                }

                if (target == null && manual.length() > 0) {
                    try {
                        target = InetAddress.getByName(manual);
                        if (!(target instanceof Inet4Address)) {
                            throw new Exception("Endereço não é IPv4");
                        }
                    } catch (Exception error) {
                        report("IP manual inválido", "");
                        return;
                    }
                }

                if (target == null) {
                    report("Servidor não encontrado. Verifique o multicast ou configure IP manual.", "");
                    return;
                }

                final InetAddress server = target;
                final int serverPort = targetPort;
                report("Conectado a " + server.getHostAddress() + " · aguardando áudio",
                        discoveredName.length() == 0 ? server.getHostAddress() : discoveredName);

                int minimumBuffer = AudioTrack.getMinBufferSize(44100,
                        AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT);
                track = new AudioTrack(AudioManager.STREAM_MUSIC, 44100,
                        AudioFormat.CHANNEL_OUT_MONO, AudioFormat.ENCODING_PCM_16BIT,
                        Math.max(minimumBuffer, 4096), AudioTrack.MODE_STREAM);
                track.play();
                byte[] buffer = new byte[2048];
                long retry = 0;

                while (run) {
                    long now = System.currentTimeMillis();
                    if (now >= retry) {
                        sendSubscribe(server, serverPort);
                        retry = now + 2000;
                    }
                    try {
                        DatagramPacket data = new DatagramPacket(buffer, buffer.length);
                        sock.receive(data);
                        if (!data.getAddress().equals(server) || data.getPort() != serverPort) {
                            continue;
                        }
                        int length = data.getLength();
                        int offset = data.getOffset();
                        if (length != 898 || buffer[offset] != 'W' || buffer[offset + 1] != 'V' ||
                                buffer[offset + 2] != 'C' || buffer[offset + 3] != '1' ||
                                buffer[offset + 4] != 1 || buffer[offset + 5] != 2 ||
                                buffer[offset + 6] != 0 || buffer[offset + 7] != 0) {
                            continue;
                        }
                        long sequence = ((buffer[offset + 8] & 255L) << 24) |
                                ((buffer[offset + 9] & 255L) << 16) |
                                ((buffer[offset + 10] & 255L) << 8) | (buffer[offset + 11] & 255L);
                        if (seqSet) {
                            long delta = (sequence - lastSeq) & 0xffffffffL;
                            if (delta == 0 || delta >= 0x80000000L) {
                                continue;
                            }
                        }
                        seqSet = true;
                        lastSeq = sequence;
                        short[] pcm = new short[441];
                        ByteBuffer.wrap(buffer, offset + 16, 882).order(ByteOrder.LITTLE_ENDIAN).asShortBuffer().get(pcm);
                        track.write(pcm, 0, pcm.length);
                    } catch (SocketTimeoutException ignored) {
                    }
                }
            } catch (Exception error) {
                if (run) {
                    report("Falha de rede ou áudio: " + error.getMessage(), "");
                }
            } finally {
                if (track != null) {
                    try {
                        track.pause();
                        track.flush();
                        track.release();
                    } catch (Exception ignored) {
                    }
                }
                if (multicastLock != null && multicastLock.isHeld()) {
                    multicastLock.release();
                }
                if (sock != null) {
                    sock.close();
                }
                if (run) {
                    ui.post(new Runnable() {
                        @Override
                        public void run() {
                            if (active) {
                                active = false;
                                showMain();
                            }
                        }
                    });
                }
            }
        }
    }
}
