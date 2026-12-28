# It's basically the same computer

*Pezz 82's Ever16 development diary · [Back to the project](../README.md)*

## The plan

Sega's System 16 arcade board has a 68000 processor. The Mega Drive has a 68000 processor. I looked at those two facts for a while, in the manner of a man who has read half a Wikipedia article, and concluded that the job was mostly done.

It does work like that, up to a point. The arcade's program really does run on the console's own processor. Everything the program then tries to talk to is missing. The video memory isn't there, the colours aren't there, and the sound board is a different animal. The FPGA in the EverDrive stands in for all of it and hopes nobody asks for ID.

There's also the matter of speed. The arcade's processor runs at 10 MHz and the Mega Drive's at 7.67. I'd describe that as nearly the same, which is also how I describe my trouser size.

## The dropped jigsaw

Riot City 0.1 ran on my console first time. The fighters, the sound and the scrolling were right. The backgrounds looked as if someone had tipped them out of the box and gone for lunch.

The console collects background pieces very quickly. Our FPGA was taking about 180 billionths of a second to look each one up, which was too slow, so plenty of squares got the piece that belonged to the previous one. The simulator had been allowing more than twice as long as the console does. It had been marking its own homework, and I'd put a gold star on it.

Now the next piece is always looked up before anyone asks. 0.2 worked. The simulator is stricter these days too.

## The invincible barbed wire

There's some barbed wire in stage 1 that you're supposed to kick to bits. I kicked it. Nothing. I am used to this in fighting games, but on this occasion it wasn't my fault.

The game only lets you hit things that are on screen. The wire has no artwork of its own until it breaks, so we'd filed it under "not there". It's there now. Kick away.

## Sixty-four colours

The arcade has thousands of colours. The Mega Drive has 64 at a time and would like you to be grateful.

So every scene has its own hand-picked set, by which I mean a computer picked them. In-between shades are made by alternating dots, which is the sort of thing that looks marvellous on an old telly and like a string vest on a new one. I thought some of the walls were a notch too vesty, so 0.7 calmed them down. If you'd rather have none of it, there's a switch.

## Mind the edges

The arcade hides a strip down each side of the picture. We faithfully hid it too. I didn't like it, so from 0.5 the picture goes right to the edges. Accuracy matters enormously to me until it's slightly annoying.

The story pictures had to keep their black frame. In 0.7 the frame ended eight dots too soon, which left Paul in the boat with a slice of his back missing and a strip of sky where it should have been. 0.8 puts Paul back together, and the sofa has confirmed it.

## A computer with a flat battery

E-Swat's program is encrypted. The key lived inside the arcade's processor, in memory kept alive by a battery. When the battery died, so did the game. It's the only copy protection I know of that eventually protected the game from its owner.

The MAME developers worked out how it all fits together years ago. Our converter borrows their method and uses the key from your own ROM set. My contribution was to ask whether E-Swat's file was just the MAME ROM with a new name on it. It is not. It's not even slightly that.

## The police car's bumper

Each E-Swat stage can open with a police car, and ours kept losing its bumper. Nobody had hit it.

The Mega Drive can draw 320 dots of sprites on one line. The car, the players and the score along the bottom wanted up to 456. Something had to go, and it was the bumper. In 0.3 the bottom row of the score moves to a different layer while the car's about. I've checked on my console and the bumper is firmly attached.

While we were there, we found a crash in the arcade game itself. If it runs out of room for new things, it writes the next one over its own list of free places. We only saw it by leaping straight to the last boss, but it's fixed anyway. I'd like it noted that I've finally found somebody else's bug.

## The boss I put off

The giant ape was the other busy spot. That's smooth on my console now. The last boss I left for a while, for two reasons. One was time. The other was that I'd have to be good at E-Swat. I have now tried him on the real thing and he works. I make no claims about how I did.

## My one good idea

Alien Syndrome was next, and I had a thought. I try to warn people when this happens.

The first two games run on the Mega Drive's own processor, which is a bit slower than the arcade's. So why not put another 68000 in the FPGA, let it run the arcade program at full speed, and leave the Mega Drive to do the drawing? I said this in the tone of a man suggesting we simply build a second house. It turned out that Jorge Cwik had already made a superb 68000 for FPGAs, that it fitted with 12% of the chip to spare, and that the arcade program then runs without one byte changed.

So the game can't slow down. If the drawing can't keep up, you miss a picture and the aliens carry on without you. I've told several people it was my idea. They were very kind about it.

## Eighteen faces

Version 0.1 ran on my console and round 1 was really good. The character select screen was not. It should show eighteen little portraits, and some of them hadn't turned up. The Mega Drive can only draw 80 sprites at once, and the faces and the writing wanted more than that. In 0.2 they're drawn as background instead, so everyone gets a seat.

The title flickered too. Its panels slide in and land, and the arcade moves each one from one layer to another at the very moment our console was peeking. For a frame or two it was on neither. Now the console waits until the arcade has finished, as you would with anyone getting changed.

I found both by pointing a camera at the telly, at 60 pictures a second. 0.2 fixed them, and the sofa has ruled in its favour.

## It isn't broken, you're just missing

Then I reported a serious fault. I'd picked up a better gun, and my shots were going straight through the first boss.

So every weapon was fired at that boss in the arcade version, in MAME. Most shots go straight through it there too. Its body ignores everything. You have to hit the thin mouth under the yellow lump, and only while it's open. I had found an authentic reproduction of a 1987 arcade game being better than me.

## Go to the exit, slowly

I did find one real fault. Rescue everyone and a sign comes up telling you to go to the exit. On my console it flickered, letters were missing and the game started dropping frames, just as I needed to leave.

The arcade writes that sign and wipes it again on every other picture. Our console was laying out all the letters from scratch each time, like a man repainting a shop front whenever someone blinks. In 0.3 the letters stay put and are simply shown or hidden. In simulation it went from losing 34 pictures in every hundred to 4 at most. I've since tried 0.3 on my console, and the sign works. My full technical report was that it runs fine, and I had to be asked twice about the sign.

## Three at once

One second-hand arcade board had now fitted in the cartridge, so naturally I asked for three more. **Shinobi**, **Monster Lair** and **Tough Turf** all use the same FPGA design. Nobody had to build a new one each time. The game file tells it where everything lives, like leaving a note for the babysitter.

I also left the PC on overnight so that it could get on with things. I went to bed. This is the most productive I have ever been.

## The blue screen of Monster Lair

Shinobi ran first time. Tough Turf ran first time. Monster Lair showed me a blue screen, and I sat there for a bit in case it was artistic.

The launcher adds up the whole of the game file to check that it arrived safely. Monster Lair's file was shorter than the others, so the launcher carried on past the end and added up whatever the last game had left lying about in memory. In simulation that part of the memory was always spotless. On my cartridge it was not. I run a cartridge the way I run a kitchen.

The file is the full length now, and the simulator gets rubbish tipped into its memory before every run. My verdict on the new version was "perfect", which I believe is the first time I've used that word about anything in this diary.

## A chip that reads the joystick

Tough Turf's arcade board has a protection chip, there to stop people copying the game. As far as I can tell, its duties are reading the joystick, passing on the sound commands and tapping the processor on the shoulder. We've replaced it with 70 bytes. I've had jobs like that.

## A lorry from nowhere

Two things were still wrong in 0.1, and I found both of them, by looking.

When Shinobi goes from one scene to the next, the picture dissolves in little squares. Ours left some of the squares out, so it looked less like a dissolve and more like a fault. And Tough Turf begins with a lorry pulling in at the left, except that we also show the strip the arcade kept covered, and in that strip there was no road. There was just a lorry, and the void.

![The lorry, now with a road](screens/turf-lorry.png)

For the lorry I suggested covering things up until it had parked, and then widening the picture as you walk. It was a proper plan, with stages. What fixed it was copying the bit of road next door and flipping it over. It's eight dots wide. I'd been about to build it a curtain.

Shinobi now draws every square in every shade. There are more of them than the console can manage at the arcade's pace, so each change takes about half as long again. It gives you time to reflect.

Both fixes are in 0.2, and both have only run in simulation. I was asked to try them on my console first. I said there was no need. If this paragraph gets longer, you'll know how that went.

## Bring your own arcade

I can't give you the games, so there's a converter. It's a single web page that runs on your own PC, and it makes exactly the file I've got or it doesn't make one at all. If a file's missing, it tells you which one. I find it a bit smug.

## Four more games, one more core

The first enemy I killed in Golden Axe gave me a sound effect that lasted considerably longer than the enemy. The music carried on underneath it. A fix for a stuck FM note passed every test we threw at it. I killed the first enemy again. BEEEEEP.

The recorded sounds gave us a better lead. The game asks for eight consecutive pages of samples. The setting we were using sent those reads beyond the end of the loaded sound data. The sound test had quietly been using the right setting all along. That’s one more reason I keep getting the Mega Drive out.

Golden Axe, Altered Beast, Bay Route and Dynamite Dux now share one FPGA file. That brings us to ten games across five cores. The new one uses 14,511 of the FPGA’s 15,408 logic elements. The cartridge scales sprites and runs the arcade CPU and sound board. The Mega Drive still has to get everything onto the screen through its own VDP.

You can see where it runs out of room in a busy Golden Axe fight. A few sprites flicker. The writing between levels needs another look too. Some of the letters have their middles filled in.

I also wanted to know which files on my SD card needed doing again. The 0.5 converter can now check an entire games folder locally. If you already converted everything with 0.4, the answer is none of them.
