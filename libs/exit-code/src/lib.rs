pub static SUCCESSFUL: i32 = 0;
pub static USER_INPUT: i32 = 1;

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn test_exit_code_successful() {
        assert_eq!(SUCCESSFUL, 0);
    }

    #[test]
    fn test_exit_code_user_input() {
        assert_eq!(USER_INPUT, 1);
    }
}
