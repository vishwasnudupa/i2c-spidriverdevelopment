# Module 3: Platform Drivers & Device Tree

## 1. Overview
In Linux, drivers are separated from hardware geometry. 
- **Driver**: "I know how to control an XYZ I2C Controller."
- **Device Tree (DT)**: "There is an XYZ Controller at Address 0x12340000."
- **Kernel Core**: Introduces them to each other ("Binding").

## 2. The Binding Process (Probe)

```mermaid
sequenceDiagram
    participant Boot as Bootloader/DTB
    participant Core as Linux Driver Core
    participant Driver as My Platform Driver
    
    Boot->>Core: Register "test,my-i2c-ctrl" at 0x12340000
    Note over Core: Device Created (struct platform_device)
    
    Driver->>Core: Register Driver (matches "test,my-i2c-ctrl")
    
    Core->>Core: Match Found! (Compatible Strings equal)
    Core->>Driver: Call .probe(pdev)
    
    Driver->>Core: platform_get_resource(MEM)
    Core-->>Driver: return 0x12340000
    
    Driver->>Core: devm_ioremap()
    Core-->>Driver: Virtual Address (e.g. 0xFFFF0000)
    
    Note over Driver: Driver Ready!
```

## 3. The Device Tree (DTS)
The Device Tree is a hierarchical structure.

```mermaid
graph TD
    Root[/] --> SOC[SoC Bus]
    SOC --> I2C[i2c@12340000]
    I2C --> EEPROM[eeprom@50]
    
    style I2C fill:#f9f,stroke:#333
    style EEPROM fill:#ccf,stroke:#333
```

Code Snippet (`my_i2c.dts`):
```dts
i2c@12340000 {
    compatible = "test,my-i2c-ctrl";  /* The Key! */
    reg = <0x12340000 0x100>;         /* The Resources */
};
```

## 4. Platform Driver Structure
The structure `platform_driver` is the glue.

```c
static struct platform_driver my_i2c_driver = {
    .probe = my_i2c_probe,
    .remove = my_i2c_remove,
    .driver = {
        .name = "my_platform_i2c",
        .of_match_table = my_i2c_of_match, /* Links to DT logic */
    },
};
```

## 5. How to Test (Simulation)
Since we are simulating, we manually create the device using `pseudo_device_init.c`.

1.  **Load Driver**: `platform_i2c_driver.ko` (Waits silently).
2.  **Load Device**: `pseudo_device_init.ko` (Triggers `probe`).
3.  **Check Logs**: `dmesg` shows the handshake.

## 6. Senior Engineer Tips
- **Deferred Probing**: If your I2C controller needs a Power Regulator (`VDD`) but the Regulator Driver hasn't loaded yet?
    - `probe()` returns `-EPROBE_DEFER`.
    - Linux puts your driver in a "Pending List" and retries later.

```mermaid
flowchart LR
    A[Probe Called] --> B{Get Regulator?}
    B -- Success --> C[Continue Init]
    B -- Failed --> D{Error Code?}
    D -- -EPROBE_DEFER --> E[Re-queue Driver]
    D -- Other --> F[Fail]
```
