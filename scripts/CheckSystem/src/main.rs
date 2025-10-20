use std::io::{self, Read};
use std::process::Command;

fn main() -> io::Result<()> {
    // Set the terminal to raw mode
    Command::new("stty").arg("raw").status().unwrap();
    Command::new("stty").arg("-echo").status().unwrap();

    println!("Press Any Key (Press \'q\' for Exit)...");

    let stdin: io::Stdin = io::stdin();
    let mut handle: io::StdinLock<'static> = stdin.lock();
    let mut buffer: Vec<u8> = Vec::new();

    loop {
        let mut byte: [u8; 1] = [0u8; 1];
        handle.read_exact(&mut byte)?;

        buffer.push(byte[0]);

        // UTF-8
        if let Ok(s) = std::str::from_utf8(&buffer) {
            if let Some(ch) = s.chars().next() {
                println!("\rOkunan: {}", ch);

                if ch == 'q' {
                    break;
                }
            }
            buffer.clear(); // Clear buffer for new characters
        }
    }

    // Adjust the terminal to normal while exiting.
    Command::new("stty").arg("sane").status().unwrap();
    Command::new("stty").arg("echo").status().unwrap();

    Ok(())
}
