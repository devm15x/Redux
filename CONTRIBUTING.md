# Contributing to Redux

So, you've decided to contribute to Redux.

Excellent. Another person willing to argue with a processor for three hours because a single bit is in the wrong place.

## Before contributing

Redux is an x86-64 kernel written in C and Assembly. It is not Linux, Windows, or a particularly complicated Minecraft mod.

You should ideally understand:

- C and basic x86-64 Assembly.
- Pointers and memory management.
- How to use Git.
- How to read documentation without experiencing a CPU stroke.

You don't need to be an expert. Asking questions is encouraged.

## Coding guidelines

- Keep code simple, readable and efficient.
- Avoid unnecessary dependencies. We are developing a kernel, not downloading the entire internet.
- Use Assembly where necessary.
- Comment complicated code. Your future self is not a mind reader.
- Don't introduce unnecessary abstractions.
- Don't fix one bug by introducing seven more.
- Respect the existing code style.

If your solution requires 14 dependencies to set a single bit, please reconsider your life choices.

## Reporting bugs

If Redux experiences a spontaneous existence failure, please provide:

- What you were doing.
- What you expected to happen.
- What actually happened.
- Your hardware or emulator configuration.
- Relevant logs and panic messages.
- Steps to reproduce the issue.

"It doesn't work" is not a bug report. It is a statement of emotional distress.

## Submitting changes

1. Fork the repository.
2. Create a branch.
3. Make your changes.
4. Compile Redux.
5. Test Redux.
6. Make sure Redux still boots.
7. Submit a pull request explaining your changes.

Please do not skip steps 4 through 6. The processor will notice.

## AI-generated code

Understand every line of code you submit.

If you cannot explain what your code does, you probably shouldn't be putting it in Ring 0.

The CPU does not accept "ChatGPT told me to" as an exception handler.

## Feature requests

Constructive suggestions are welcome, especially those involving:

- Performance improvements.
- Hardware support.
- Memory management.
- Userspace functionality.
- Kernel stability.

No, we are not adding an AI assistant to the kernel.

No, Redux will not hack Google.

No, downloading more RAM will not fix the allocator.

## Behaviour

Be respectful. Technical disagreements are welcome, personal attacks are not.

Beginners are welcome. Everyone has caused their first triple fault at some point.

## Licensing

By contributing, you agree that your contributions will be licensed under Redux's existing GPLv3 license.

## Final words

Redux is a project built out of curiosity, experimentation and the unreasonable desire to actually control a computer.

Have fun, read the documentation, and may your page tables remain present.

**Happy coding, and may the computer not do poo.**
