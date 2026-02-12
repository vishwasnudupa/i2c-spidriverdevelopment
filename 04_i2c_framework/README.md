# Module 4: Integrate with I2C Framework

## 1. Overview
This is the "Real Deal". We stop inventing our own character devices (`/dev/dumb...`) and integrate with the **Standard Linux I2C Subsystem**.
This allows standard tools like `i2cdetect`, `i2cget` and other kernel drivers to use our controller.

## 2. Architecture: The I2C Subsystem Layers

```mermaid
graph TD
    User[User Space (i2c-tools)] --> DevIf[/dev/i2c-3]
    DevIf --> Core[I2C Core (i2c-core.c)]
    
    subgraph "Your Driver"
        Adapter[Struct i2c_adapter]
        Algo[Struct i2c_algorithm]
    end
    
    Core --> Adapter
    Adapter --> Algo
    Algo --> Hardware[Simulated Hardware]
```

### Key Structures
1.  **`i2c_adapter`**: The physical controller object. Registered with the Core.
2.  **`i2c_algorithm`**: The methods. "Here is how you ask me to send data."
    - `.master_xfer`: The function called by the Core to send a list of messages.

## 3. Data Flow
When you run `i2cset -y 3 0x50 0x10 0xAB` (Write 0xAB to Reg 0x10):

```mermaid
sequenceDiagram
    participant App as i2cset
    participant Core as i2c-core
    participant Driver as My Adapter (master_xfer)
    participant HW as Simulated IO
    
    App->>Core: ioctl(I2C_RDWR)
    Note right of App: Msg[0]: Addr 0x50, Write 0x10, 0xAB
    
    Core->>Driver: master_xfer(msg_array, num=1)
    
    Driver->>HW: Write Address 0x50
    Driver->>HW: Write Data 0x10
    Driver->>HW: Write Data 0xAB
    
    HW-->>Driver: All ACKs Received
    Driver-->>Core: Return Success (1 msg processed)
    Core-->>App: Return Success
```

## 4. How to Test
1.  **Load Module**: `sudo insmod i2c_adapter_driver.ko`
2.  **List Busses**: `i2cdetect -l` (Find which number got assigned, e.g., `i2c-3`).
3.  **Scan**:
    ```bash
    sudo i2cdetect -y 3
    ```
    This command tries to Read from **every address** (0x03 to 0x77).
    - If `master_xfer` returns success/ACK, it prints the number.
    - If `master_xfer` returns error/NACK, it prints `--`.

## 5. Senior Engineer Tips
- **Bit-Banging**: If your hardware has no "Controller" but just 2 GPIO pins, Linux has a helper `i2c-algo-bit`. You just provide functions to `setsda`, `setscl`, `getsda`. Linux implements the entire I2C protocol (Start, Stop, Ack) by toggling your pins.
