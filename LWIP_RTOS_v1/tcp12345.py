import socket
from datetime import datetime

def start_server():
    host = '0.0.0.0'  # Listen on all interfaces
    port = 12345      # Create the TCP/IP socket
    
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    # Reuse the port if closed unexpectedly
    s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    
    try:
        s.bind((host, port))
        s.listen(5)
        print(f"[{datetime.now().strftime('%H:%M:%S')}] Server started on port {port}")
        print("Waiting for STM32 connection...")
        
        while True:
            try:
                conn, addr = s.accept()
                print(f"\n[{datetime.now().strftime('%H:%M:%S')}] Connected by {addr}!")
                
                with conn:
                    while True:
                        data = conn.recv(1024)
                        if not data:
                            print(f"[{datetime.now().strftime('%H:%M:%S')}] Client closed the connection.")
                            break
                        
                        timestamp = datetime.now().strftime('%H:%M:%S.%f')[:-3]
                        # Try to decode, if it fails, display raw bytes
                        try:
                            msg = data.decode('utf-8').strip()
                        except UnicodeDecodeError:
                            msg = f"Bytes: {data.hex()}"
                        
                        print(f"[{timestamp}] Received: {msg}")
            
            except ConnectionResetError:
                print(f"[{datetime.now().strftime('%H:%M:%S')}] Error: Connection reset (the STM32 has reset).")
            except Exception as e:
                print(f"[{datetime.now().strftime('%H:%M:%S')}] Unexpected error: {e}")
                
            print("Waiting for new connection...")
            
    except Exception as e:
        print(f"Could not start the server: {e}")
    finally:
        s.close()

if __name__ == "__main__":
    start_server()
