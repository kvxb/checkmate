package services;

import repositories.MilestoneRepository;
import repositories.TicketRepository;
import milestones.Milestone;
import io.CommandInput;
import java.util.List;

public class MilestoneService {
    private final MilestoneRepository milestoneRepository;
    private final TicketRepository ticketRepository;

    public MilestoneService(final MilestoneRepository milestoneRepository,
                           final TicketRepository ticketRepository) {
        this.milestoneRepository = milestoneRepository;
        this.ticketRepository = ticketRepository;
    }

    /** */
    public Milestone getMilestone(final String name) {
        return milestoneRepository.findById(name).orElse(null);
    }

    public List<Milestone> getAllMilestones() {
        return milestoneRepository.findAll();
    }

    /** */
    public void addMilestone(final CommandInput command) {
    }

    /** */
    public Milestone getMilestoneFromTicketID(final int ticketId) {
        return milestoneRepository.findContainingTicket(ticketId)
            .orElse(null);
    }
}
