# Example Scenario
The current scenario is an example of a cooperstive kitchen environment, in which the human and robot Cook a stew and set a table within a time constraint.
The cooking process currently concists of only two ingredients, carrots and mushrooms. The mushrooms must be seared first and than combined with the carrots in the pot. The Duo must keep track of time so that the mushrooms are seared for thr optimal amount of time and do not burn, furthermore the stew must cook for a minimum amount of time until plating, the longer the better.
Simultaniously the table must be set with 4 bowls and the pot stew at the end.
The faster the whole process is completed the better is the score.

1. Cooking the stew
	1. Sear mushrooms for 1 Minute, after 1.5 minutes they are burned
	2. Combine mushrooms and carrots in the pot
	3. Let the stew simmer on the stove until plating a minimum of 1 Minute
2. Set the table
	1. Take the 4 plated and place on on each of the 4 mats
3. Plating
	1. Bring the pot to the middle of the table
4. Finished

**Scoring**
- For each carrot added to the pot get 10 Points
- for each mushroom added to the pot get
	- 10 points, when seared  less than 1 Minute
	- 20 points, when seared between 1 and 1.5 Minutes
	- 5 points when seared longer than 1.5 Minutes
- get 5 points, when the Pot simmered for 1 Minute
	- for each further 30 seconds get 1 point
- For each plate on the table get 3 Points
- For each 30 seconds loose 2 points
- when all plated and the Pot are on the table, time is stoped