# Individual forum participation drafts

The assignment requires each student to post one meaningful question about another group’s work and one thoughtful response in the discussion forum. These are templates; tailor them to the specific group’s presentation and post each student’s own contribution.

## Question to another group

“Your presentation showed [specific mechanism/result]. How did you measure the worst-case response time under [specific high-load or fault condition], and what happens to the actuator if the sensor update is late or invalid? I’m asking because in our QNX SIL demo, synchronous server work before MsgReply caused a deadline miss even though the sensor computation itself was short.”

## Response if asked about our design

“Thanks for the question. We used four synthetic UWB anchor ranges and injected a known NLOS bias every fifth frame. Our baseline used all ranges; our educational resolution omitted the flagged synthetic range. This is not the source paper’s IUKF and our result is not comparable to its field experiment. We also tested QNX MsgSend blocking with a 100 ms deadline and deferred analytics until after the reply. The measurements are from a VMware guest, so we describe them as observed run data rather than WCET proof.”

Before posting, name the specific other group and refer to something they actually presented. Each student should write and submit their own post; do not use one shared generic post for all members.
