use clap::Parser;
use std::fs;
use std::path::PathBuf;

#[derive(Parser)]
#[command(name = "zrud-fmt")]
#[command(about = "Auto-formatter for Zrud Code (.zrud, .zd)")]
struct Cli {
    #[arg(help = "Input file or directory")]
    input: PathBuf,

    #[arg(short = 'c', long = "check", help = "Check formatting without modifying")]
    check: bool,

    #[arg(short = 'w', long = "write", help = "Write formatted output (default)")]
    write: bool,
}

fn format_source(source: &str) -> String {
    let mut result = String::new();
    let mut indent_level: usize = 0;
    let indent_str = "    "; // 4 spaces

    for line in source.lines() {
        let trimmed = line.trim();

        // Skip empty lines
        if trimmed.is_empty() {
            result.push('\n');
            continue;
        }

        // Decrease indent for closing braces
        if trimmed.starts_with('}') || trimmed.starts_with("}") {
            if indent_level > 0 {
                indent_level -= 1;
            }
        }

        // Add indentation
        for _ in 0..indent_level {
            result.push_str(indent_str);
        }

        result.push_str(trimmed);
        result.push('\n');

        // Increase indent for opening braces
        if trimmed.ends_with('{') {
            indent_level += 1;
        }
    }

    result
}

fn process_file(path: &PathBuf, check: bool, write: bool) -> Result<(), Box<dyn std::error::Error>> {
    let content = fs::read_to_string(path)?;
    let formatted = format_source(&content);

    if check {
        if content != formatted {
            println!("{}: formatting differs", path.display());
            std::process::exit(1);
        }
    } else if write {
        fs::write(path, &formatted)?;
        println!("{}: formatted", path.display());
    } else {
        print!("{}", formatted);
    }

    Ok(())
}

fn main() -> Result<(), Box<dyn std::error::Error>> {
    let cli = Cli::parse();

    if cli.input.is_dir() {
        for entry in walkdir::WalkDir::new(&cli.input) {
            let entry = entry?;
            let path = entry.path();
            if path.extension().map_or(false, |ext| ext == "zrud" || ext == "zd") {
                process_file(&path.to_path_buf(), cli.check, cli.write)?;
            }
        }
    } else {
        process_file(&cli.input, cli.check, cli.write)?;
    }

    Ok(())
}
