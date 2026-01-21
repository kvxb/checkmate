use clap::Parser;
use std::path::PathBuf;

#[derive(Parser, Debug)]
#[command(author, version, about)]
pub struct Args {
    pub path: Option<PathBuf>,

    #[arg(short, long, default_value_t = false)]
    pub aggressive: bool,

}
