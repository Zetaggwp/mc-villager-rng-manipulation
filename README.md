A tool to predict Villager RNG in MC Java 26.1+

Use it at https://zetaggwp.itch.io/minecraft-villager-rng-manipulation

Currently requiring a significant refactor.

# Usage Guide

## 1 World Seed Method.

Introduce Your World Seed and hit Send (Support for text based seeds is currently not available).

Then, in-game, roll a villager until you get one with an enchanted book.

Insert the enchantment, price and level and hit Match

The Game Will Calculate Your Possible Sequence Seed and show you how many Possible Seeds there are.

Roll a villager again.

If it doesn't sell a book, hit None. 
If it does, insert the values and hit Match again.


If the text changes to Seed not found, you must have made a mistake when inputting values (or your current seed is over 1000000 iterations away, which is unlikely barring file manipulation), try again from the start.

Repeat until the text changes to Insert Desired Trade.

When that happens, you can insert what enchantment you want, what the maximum price you want  and what level you want.
You can turn on Save Log, we'll talk about it later.

If you hit Search, the game will calculate how many iterations you need to perform to get a trade that satisfies the search parameters.

If you turn on save Log before hitting search, the tool will ask you to download a txt file with Every Single iteration Until the desired value, so that you can check for other enchantments along the way to your desired one.

## 2 Using the file.
In-game, roll a villager once, it doesn't matter what it rolls.
Navigate to world_folder/data/minecraft.
Extract the random_sequences.dat file (open it in Winrar or 7zip or whatever) [I couldn't be bothered with implementing decompression myself or using an external lib]
Drop the result file into the program.

You can now search.
You can insert what enchantment you want, what the maximum price you want  and what level you want.
You can turn on Save Log, we'll talk about it later.

If you hit Search, the game will calculate how many iterations you need to perform to get a trade that satisfies the search parameters.

If you turn on save Log before hitting search, the tool will ask you to download a txt file with Every Single iteration Until the desired value, so that you can check for other enchantments along the way to your desired one.


Developed with [Raylib](https://github.com/raysan5/raylib)
