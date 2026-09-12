package search.filters;

import tickets.Ticket;

public interface TicketFilterStrategy extends FilterStrategy<Ticket> {
    /** */
    String getFilterName();
}
